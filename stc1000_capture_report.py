#!/usr/bin/env python3
"""Rank an STC1000 capture against all repository references.

Reports timing quality, channel duty factors, dominant 7-bit masks, and both
modal phase-profile similarity and full 128-state phase-distribution similarity.
Similarity scores are diagnostic only; they are not a temperature decoder.
"""
from __future__ import annotations

import argparse
import hashlib
import re
import statistics
import sys
from collections import Counter
from pathlib import Path

import stc1000_decoder as decoder
from stc1000_profile_diagnostics import phase_distribution_alignments, profile_alignments
from stc1000_repeatability import Capture

LABEL_RE = re.compile(r"^stc1000_capture_(\d+)_(\d+)")


def filename_label(path: Path) -> float | None:
    match = LABEL_RE.match(path.stem)
    return float(f"{int(match.group(1))}.{int(match.group(2))}") if match else None


def load_capture(path: Path) -> tuple[Capture, dict]:
    timestamps, masks, sample_us = decoder.load_capture(path)
    intervals = [b - a for a, b in zip(timestamps, timestamps[1:])]
    if not intervals or any(delta <= 0 for delta in intervals):
        raise ValueError(f"{path}: timestamps must be strictly increasing")
    median_us = statistics.median(intervals)
    timing = decoder.estimate_scan_period(timestamps, masks, sample_us)
    profile = decoder.make_profile(
        timestamps, masks, timing["period_us"], bins=decoder.PHASE_BINS
    )
    duty = [
        100.0 * sum(bool(mask & (1 << bit)) for mask in masks) / len(masks)
        for bit in range(7)
    ]
    capture = Capture(
        name=path.name, timestamps=timestamps, masks=masks, sample_us=sample_us,
        period_us=timing["period_us"], profile=profile, channel_duty_pct=duty,
    )
    summary = {
        "sample_count": len(masks),
        "duration_us": timestamps[-1] - timestamps[0],
        "median_interval_us": median_us,
        "min_interval_us": min(intervals),
        "max_interval_us": max(intervals),
        "exact_median_intervals": sum(delta == median_us for delta in intervals),
        "outside_tolerance": sum(
            delta < median_us - 5 or delta > median_us + 5 for delta in intervals
        ),
        "interval_count": len(intervals),
        "timing": timing,
        "duty": duty,
        "mask_sha256": hashlib.sha256(bytes(masks)).hexdigest(),
        "mask_counts": Counter(masks),
    }
    return capture, summary


def compare_captures(target: Capture, reference: Capture) -> dict:
    modal = profile_alignments(target.profile, reference.profile)[0]
    distribution = phase_distribution_alignments(
        target, reference, bins=decoder.PHASE_BINS
    )[0]
    return {
        "modal_similarity": modal["similarity"],
        "modal_exact": modal["exact"],
        "modal_shift": modal["shift"],
        "distribution_similarity": distribution["similarity"],
        "distribution_distance": distribution["distance"],
        "distribution_shift": distribution["shift"],
    }


def multi_resolution(target: Capture, reference: Capture) -> list[dict]:
    results = []
    for bins in (40, 80, 160, 320):
        a = decoder.make_profile(target.timestamps, target.masks, target.period_us, bins=bins)
        b = decoder.make_profile(reference.timestamps, reference.masks, reference.period_us, bins=bins)
        modal = profile_alignments(a, b)[0]
        distribution = phase_distribution_alignments(target, reference, bins=bins)[0]
        results.append({
            "bins": bins,
            "modal_similarity": modal["similarity"],
            "modal_exact": modal["exact"],
            "modal_shift": modal["shift"],
            "distribution_similarity": distribution["similarity"],
            "distribution_shift": distribution["shift"],
            "samples_per_bin_target": len(target.masks) / bins,
            "samples_per_bin_reference": len(reference.masks) / bins,
        })
    return results


def format_label(path: Path) -> str:
    label = filename_label(path)
    return f"{label:.1f} C" if label is not None else "unlabelled"


def print_report(target_path, target, summary, references, top):
    print("STC1000 capture report")
    print(f"Capture: {target_path.name} ({format_label(target_path)})")
    print(f"Samples: {summary['sample_count']}; duration: {summary['duration_us']:.0f} us")
    print(
        f"Sample interval: median {summary['median_interval_us']:.2f} us; "
        f"range {summary['min_interval_us']:.0f}..{summary['max_interval_us']:.0f} us; "
        f"{summary['exact_median_intervals']}/{summary['interval_count']} exact-median"
    )
    print(
        f"Outside median +/-5 us: {summary['outside_tolerance']}/"
        f"{summary['interval_count']}"
    )
    timing = summary["timing"]
    print(
        f"Scan period: {timing['period_us']:.1f} us ({timing['frequency_hz']:.3f} Hz); "
        f"80-bin modal stability {timing['phase_stability'] * 100:.2f}%"
    )
    print("Channel duty: " + ", ".join(
        f"CH{i + 1}={value:.3f}%" for i, value in enumerate(summary["duty"])
    ))
    print(f"Mask SHA-256: {summary['mask_sha256']}")
    print("Most common 7-bit masks:")
    for mask, count in summary["mask_counts"].most_common(12):
        print(f"  0x{mask:02X} ({mask:07b}): {count} ({100 * count / len(target.masks):.3f}%)")

    ranked = []
    for path, reference in references:
        ranked.append((path, reference, compare_captures(target, reference)))
    by_modal = sorted(
        ranked,
        key=lambda x: (x[2]["modal_similarity"], x[2]["modal_exact"]),
        reverse=True,
    )
    by_distribution = sorted(
        ranked, key=lambda x: x[2]["distribution_similarity"], reverse=True
    )

    print("\\nNearest references by 80-bin modal profile:")
    print("  reference | modal bits | exact masks | full distribution | shift")
    for path, _, result in by_modal[:top]:
        print(
            f"  {path.name} | {result['modal_similarity'] * 100:.3f}% | "
            f"{result['modal_exact'] * 100:.3f}% | "
            f"{result['distribution_similarity'] * 100:.3f}% | {result['modal_shift']}/80"
        )
    print("\\nNearest references by full 128-state distribution:")
    print("  reference | full distribution | modal bits | exact masks | shift")
    for path, _, result in by_distribution[:top]:
        print(
            f"  {path.name} | {result['distribution_similarity'] * 100:.3f}% | "
            f"{result['modal_similarity'] * 100:.3f}% | "
            f"{result['modal_exact'] * 100:.3f}% | {result['distribution_shift']}/80"
        )

    selected = {item[0] for item in by_modal[:min(top, 4)]}
    label = filename_label(target_path)
    if label is not None:
        selected.update(path for path, _, _ in ranked if filename_label(path) == label)
    if selected:
        print("\\nResolution sensitivity for nearest / same-label references:")
        for path, reference, _ in ranked:
            if path not in selected:
                continue
            print(f"  {path.name} ({format_label(path)})")
            for item in multi_resolution(target, reference):
                print(
                    f"    {item['bins']:3d} bins: modal {item['modal_similarity'] * 100:.3f}%, "
                    f"exact {item['modal_exact'] * 100:.3f}%, "
                    f"full distribution {item['distribution_similarity'] * 100:.3f}%; "
                    f"samples/bin {item['samples_per_bin_target']:.1f}/"
                    f"{item['samples_per_bin_reference']:.1f}"
                )
    print(
        "\\nNOTE: waveform similarities are not decoded temperatures. "
        "No physical LED-segment or Cool/Heat/Set assignment is inferred."
    )


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Rank one STC1000 CSV against all repository captures."
    )
    parser.add_argument("capture", type=Path, help="CSV to analyze")
    parser.add_argument(
        "--calibration-dir", type=Path, default=Path(__file__).resolve().parent,
        help="Directory containing stc1000_capture_*.csv reference files",
    )
    parser.add_argument("--top", type=int, default=8, help="Number of references per ranking")
    args = parser.parse_args()
    if args.top < 1:
        parser.error("--top must be at least 1")
    try:
        target_path = args.capture.resolve()
        target, summary = load_capture(target_path)
        references = []
        for path in sorted(args.calibration_dir.glob("stc1000_capture_*.csv")):
            if path.resolve() == target_path:
                continue
            try:
                reference, _ = load_capture(path)
            except (OSError, ValueError) as exc:
                print(f"Warning: skipping {path.name}: {exc}", file=sys.stderr)
                continue
            references.append((path, reference))
        if not references:
            raise ValueError("no other usable stc1000_capture_*.csv references found")
        print_report(target_path, target, summary, references, args.top)
    except (OSError, ValueError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

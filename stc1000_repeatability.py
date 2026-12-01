#!/usr/bin/env python3
"""Repeatability analysis for multiple STC1000 CSV captures stored in a ZIP.

The archive is read in place: members are never extracted to the filesystem.
This script compares phase-folded waveforms and reports capture-to-capture
variation. It does not infer a temperature from waveform similarity.
"""

from __future__ import annotations

import argparse
import csv
import io
import statistics
import sys
import zipfile
from dataclasses import dataclass
from pathlib import Path

import stc1000_decoder as decoder

CHANNELS = [f"CH{i}" for i in range(1, 8)]
PHASE_BINS = decoder.PHASE_BINS
MAX_ARCHIVE_BYTES = 50 * 1024 * 1024
MAX_UNCOMPRESSED_BYTES = 100 * 1024 * 1024
MAX_CSV_FILES = 100


@dataclass
class Capture:
    name: str
    timestamps: list[float]
    masks: list[int]
    sample_us: float
    period_us: float
    profile: tuple[list[int], list[float]]
    channel_duty_pct: list[float]


def parse_capture(name: str, content: bytes) -> Capture:
    """Parse one CSV member without extracting it from the ZIP."""
    try:
        text = content.decode("utf-8-sig")
    except UnicodeDecodeError as exc:
        raise ValueError(f"{name}: CSV is not UTF-8 encoded") from exc

    reader = csv.DictReader(io.StringIO(text))
    if not reader.fieldnames:
        raise ValueError(f"{name}: missing CSV header")
    missing = [field for field in ("Time_us", *CHANNELS) if field not in reader.fieldnames]
    if missing:
        raise ValueError(f"{name}: missing columns: {', '.join(missing)}")

    timestamps: list[float] = []
    masks: list[int] = []
    for line_no, row in enumerate(reader, start=2):
        try:
            timestamp = float(row["Time_us"])
            mask = 0
            for bit, channel in enumerate(CHANNELS):
                value = int(float(row[channel]))
                if value not in (0, 1):
                    raise ValueError(f"{channel} is {value}, expected 0 or 1")
                mask |= value << bit
        except (TypeError, ValueError) as exc:
            raise ValueError(f"{name}:{line_no}: invalid sample: {exc}") from exc
        timestamps.append(timestamp)
        masks.append(mask)

    if len(masks) < 500:
        raise ValueError(f"{name}: too few samples ({len(masks)})")

    intervals = [b - a for a, b in zip(timestamps, timestamps[1:])]
    if not intervals or any(delta <= 0 for delta in intervals):
        raise ValueError(f"{name}: timestamps must be strictly increasing")
    sample_us = statistics.median(intervals)

    period = decoder.estimate_scan_period(timestamps, masks, sample_us)
    profile = decoder.make_profile(timestamps, masks, period["period_us"])
    duty = [
        100.0 * sum(bool(mask & (1 << bit)) for mask in masks) / len(masks)
        for bit in range(7)
    ]
    return Capture(
        name=name,
        timestamps=timestamps,
        masks=masks,
        sample_us=sample_us,
        period_us=period["period_us"],
        profile=profile,
        channel_duty_pct=duty,
    )


def load_archive(path: Path, include_substring: str | None = None) -> list[Capture]:
    """Load valid CSV captures from a ZIP, with optional member-name filtering."""
    if not path.is_file():
        raise FileNotFoundError(f"ZIP archive not found: {path}")
    if path.stat().st_size > MAX_ARCHIVE_BYTES:
        raise ValueError(
            f"ZIP archive is too large ({path.stat().st_size} bytes; "
            f"limit {MAX_ARCHIVE_BYTES})"
        )

    captures: list[Capture] = []
    with zipfile.ZipFile(path) as archive:
        members = [
            info for info in archive.infolist()
            if (
                not info.is_dir()
                and info.filename.lower().endswith(".csv")
                and (
                    include_substring is None
                    or include_substring in info.filename
                )
            )
        ]
        if len(members) > MAX_CSV_FILES:
            raise ValueError(
                f"ZIP contains {len(members)} CSV files; limit is {MAX_CSV_FILES}"
            )
        total_size = sum(info.file_size for info in members)
        if total_size > MAX_UNCOMPRESSED_BYTES:
            raise ValueError(
                f"Uncompressed CSV data is too large ({total_size} bytes; "
                f"limit {MAX_UNCOMPRESSED_BYTES})"
            )

        for info in members:
            if info.file_size > MAX_UNCOMPRESSED_BYTES:
                raise ValueError(f"{info.filename}: member exceeds size limit")
            try:
                content = archive.read(info)
                captures.append(parse_capture(info.filename, content))
            except (OSError, RuntimeError, zipfile.BadZipFile, ValueError) as exc:
                print(f"Warning: skipping {info.filename}: {exc}", file=sys.stderr)

    if len(captures) < 2:
        raise ValueError(
            f"Need at least two valid CSV captures in {path}; found {len(captures)}"
        )
    return captures


def load_reference(path: Path) -> Capture:
    """Load one reference CSV from the repository."""
    timestamps, masks, sample_us = decoder.load_capture(path)
    period = decoder.estimate_scan_period(timestamps, masks, sample_us)
    profile = decoder.make_profile(timestamps, masks, period["period_us"])
    duty = [
        100.0 * sum(bool(mask & (1 << bit)) for mask in masks) / len(masks)
        for bit in range(7)
    ]
    return Capture(
        name=path.name,
        timestamps=timestamps,
        masks=masks,
        sample_us=sample_us,
        period_us=period["period_us"],
        profile=profile,
        channel_duty_pct=duty,
    )


def print_reference_comparison(
    captures: list[Capture],
    reference: Capture,
    output=sys.stdout,
) -> None:
    """Compare every ZIP capture against a separately labeled reference."""
    results = [
        (capture, compare_capture_profiles(capture, reference))
        for capture in captures
    ]
    similarities = [item[1]["similarity_pct"] for item in results]
    exact_scores = [item[1]["exact_pct"] for item in results]
    print(
        f"Comparison with calibration reference {reference.name}: "
        f"{len(results)} captures",
        file=output,
    )
    for capture, metrics in results:
        changed = ", ".join(
            f"CH{bit + 1}={value:.2f}%"
            for bit, value in enumerate(metrics["channel_change_pct"])
            if value >= 0.05
        ) or "none"
        print(
            f"  {capture.name}: similarity={metrics['similarity_pct']:.2f}%, "
            f"exact={metrics['exact_pct']:.2f}%, "
            f"changed_bins={metrics['differing_bins']}/{PHASE_BINS}, "
            f"changed={changed}, "
            f"phase_changes={';'.join(metrics['phase_differences']) or 'none'}",
            file=output,
        )
    print(
        "ZIP-to-reference similarity: "
        f"median={statistics.median(similarities):.2f}%, "
        f"mean={_mean(similarities):.2f}%, "
        f"min={min(similarities):.2f}%, max={max(similarities):.2f}%",
        file=output,
    )
    print(
        "ZIP-to-reference exact-state agreement: "
        f"median={statistics.median(exact_scores):.2f}%, "
        f"mean={_mean(exact_scores):.2f}%",
        file=output,
    )
    exact_count = sum(
        metrics["similarity_pct"] >= 100.0 - 1e-9
        and metrics["exact_pct"] >= 100.0 - 1e-9
        for _, metrics in results
    )
    print(
        f"Phase-profile identical to calibration reference: "
        f"{exact_count}/{len(results)} captures",
        file=output,
    )


def compare_capture_profiles(a: Capture, b: Capture) -> dict:
    """Compare two phase profiles and quantify per-channel changes."""
    profile_a = a.profile
    profile_b = b.profile
    match = decoder.compare_profiles(profile_a, profile_b)
    states_a, conf_a = profile_a
    states_b, conf_b = profile_b
    bins = min(len(states_a), len(states_b))

    channel_weight = [0.0] * 7
    total_weight = 0.0
    differing_bins = 0
    for phase in range(bins):
        other = (phase + match["shift"]) % bins
        weight = min(conf_a[phase], conf_b[other])
        total_weight += weight
        changed = states_a[phase] ^ states_b[other]
        if changed:
            differing_bins += 1
            for bit in range(7):
                if changed & (1 << bit):
                    channel_weight[bit] += weight

    percentages = [
        100.0 * value / total_weight if total_weight else 0.0
        for value in channel_weight
    ]
    phase_differences = []
    for phase in range(bins):
        other = (phase + match["shift"]) % bins
        before = states_a[phase]
        after = states_b[other]
        if before != after:
            phase_differences.append(
                f"{phase}:0x{before:02X}->0x{after:02X}"
            )
    return {
        "similarity_pct": 100.0 * match["similarity"],
        "exact_pct": 100.0 * match["exact"],
        "shift": match["shift"],
        "differing_bins": differing_bins,
        "channel_change_pct": percentages,
        "phase_differences": phase_differences,
    }


def exact_profile_clusters(captures: list[Capture]) -> list[list[str]]:
    """Group captures with identical phase states after circular alignment."""
    clusters: list[list[Capture]] = []
    for capture in captures:
        for cluster in clusters:
            match = compare_capture_profiles(capture, cluster[0])
            if match["similarity_pct"] >= 100.0 - 1e-9 and match["exact_pct"] >= 100.0 - 1e-9:
                cluster.append(capture)
                break
        else:
            clusters.append([capture])
    return [[capture.name for capture in cluster] for cluster in clusters]


def _mean(values):
    return statistics.mean(values) if values else 0.0


def _population_sd(values):
    return statistics.pstdev(values) if len(values) > 1 else 0.0


def print_repeatability_report(captures: list[Capture], output=sys.stdout) -> None:
    """Print per-capture metrics and a complete pairwise repeatability report."""
    count = len(captures)
    periods = [capture.period_us for capture in captures]
    sample_intervals = [capture.sample_us for capture in captures]
    duties = [
        [capture.channel_duty_pct[bit] for capture in captures]
        for bit in range(7)
    ]

    print(f"ZIP repeatability report: {count} valid CSV captures", file=output)
    print("Capture inventory:", file=output)
    for capture in captures:
        print(
            f"  {capture.name}: samples={len(capture.masks)}, "
            f"duration={capture.timestamps[-1] - capture.timestamps[0]:.1f} us, "
            f"dt={capture.sample_us:.3f} us, "
            f"scan={capture.period_us:.1f} us "
            f"({1_000_000.0 / capture.period_us:.2f} Hz)",
            file=output,
        )

    print(
        "Scan period: "
        f"mean={_mean(periods):.2f} us, "
        f"population_sd={_population_sd(periods):.2f} us, "
        f"range={min(periods):.2f}..{max(periods):.2f} us",
        file=output,
    )
    print(
        "Sample interval: "
        f"mean={_mean(sample_intervals):.3f} us, "
        f"population_sd={_population_sd(sample_intervals):.3f} us",
        file=output,
    )
    print("Channel high-level duty-cycle across captures:", file=output)
    for bit, values in enumerate(duties):
        print(
            f"  CH{bit + 1}: mean={_mean(values):.3f}%, "
            f"sd={_population_sd(values):.3f}%, "
            f"range={min(values):.3f}..{max(values):.3f}%",
            file=output,
        )

    pairs = []
    for index, a in enumerate(captures):
        for b in captures[index + 1:]:
            result = compare_capture_profiles(a, b)
            pairs.append((a.name, b.name, result))

    similarities = [item[2]["similarity_pct"] for item in pairs]
    exact_scores = [item[2]["exact_pct"] for item in pairs]
    print(
        f"Pairwise comparisons: {len(pairs)} "
        f"(expected {count * (count - 1) // 2})",
        file=output,
    )
    print(
        "Pairwise phase-profile similarity: "
        f"median={statistics.median(similarities):.2f}%, "
        f"mean={_mean(similarities):.2f}%, "
        f"min={min(similarities):.2f}%, "
        f"max={max(similarities):.2f}%",
        file=output,
    )
    print(
        "Pairwise exact-state agreement: "
        f"median={statistics.median(exact_scores):.2f}%, "
        f"mean={_mean(exact_scores):.2f}%, "
        f"min={min(exact_scores):.2f}%, "
        f"max={max(exact_scores):.2f}%",
        file=output,
    )

    worst = min(pairs, key=lambda item: item[2]["similarity_pct"])
    best = max(pairs, key=lambda item: item[2]["similarity_pct"])
    print(
        f"Least similar pair: {worst[0]} <-> {worst[1]} "
        f"({worst[2]['similarity_pct']:.2f}%, "
        f"exact={worst[2]['exact_pct']:.2f}%)",
        file=output,
    )
    print("Phase-profile exact-match groups:", file=output)
    for index, group in enumerate(exact_profile_clusters(captures), start=1):
        print(
            f"  group {index} ({len(group)}): " + ", ".join(group),
            file=output,
        )
    print(
        f"Most similar pair: {best[0]} <-> {best[1]} "
        f"({best[2]['similarity_pct']:.2f}%, "
        f"exact={best[2]['exact_pct']:.2f}%)",
        file=output,
    )

    print("Mean confidence-weighted changed-channel share across pairs:", file=output)
    for bit in range(7):
        values = [pair[2]["channel_change_pct"][bit] for pair in pairs]
        print(
            f"  CH{bit + 1}: {_mean(values):.3f}% "
            f"(pairwise sd={_population_sd(values):.3f}%)",
            file=output,
        )

    print(
        "Interpretation: these are within-temperature repeatability metrics. "
        "High similarity does not decode a temperature or identify a physical "
        "LED segment; phase alignment can hide capture-start offsets.",
        file=output,
    )


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Analyze repeatability of STC1000 CSV captures stored in a ZIP."
    )
    parser.add_argument(
        "archive",
        nargs="?",
        type=Path,
        default=Path(__file__).resolve().parent / "Downloads.zip",
        help="ZIP archive containing the measurement CSV files (default: Downloads.zip)",
    )
    parser.add_argument(
        "--include-substring",
        default=None,
        help="Only analyze CSV members whose archive path contains this string",
    )
    parser.add_argument(
        "--reference",
        type=Path,
        default=None,
        help="Optional external calibration CSV to compare against every ZIP capture",
    )
    args = parser.parse_args()
    try:
        captures = load_archive(args.archive, include_substring=args.include_substring)
        print_repeatability_report(captures)
        if args.reference is not None:
            reference = load_reference(args.reference)
            print_reference_comparison(captures, reference)
    except (OSError, ValueError, zipfile.BadZipFile) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

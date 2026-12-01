#!/usr/bin/env python3
"""Pairwise, phase-aligned comparison of labeled STC1000 captures.

By default, only captures with the same integer-degree label are compared.
Use --all to include pairs with different integer-degree labels.
The output is CSV on stdout so it can be saved or plotted directly.
"""

from __future__ import annotations

import argparse
import csv
import sys
from pathlib import Path

import stc1000_decoder as decoder


def load_profiles(directory: Path):
    """Load each labeled capture once and calculate its phase profile."""
    profiles = []
    for path in sorted(directory.glob("stc1000_capture_*.csv")):
        label = decoder.label_from_filename(path)
        if label is None:
            continue
        try:
            timestamps, masks, sample_us = decoder.load_capture(path)
            summary = decoder.estimate_scan_period(timestamps, masks, sample_us)
            profile = decoder.make_profile(
                timestamps, masks, summary["period_us"]
            )
        except (OSError, ValueError) as exc:
            print(
                f"Warning: skipping {path.name}: {exc}",
                file=sys.stderr,
            )
            continue
        profiles.append((label, path.name, profile))
    return profiles


SEGMENT_PATTERNS = {
    0: frozenset("abcdef"),
    1: frozenset("bc"),
    2: frozenset("abdeg"),
    3: frozenset("abcdg"),
    4: frozenset("bcfg"),
    5: frozenset("acdfg"),
    6: frozenset("acdefg"),
    7: frozenset("abc"),
    8: frozenset("abcdefg"),
    9: frozenset("abcdfg"),
}


def tenths_digit(label: float) -> int:
    """Return the tenths digit from a filename temperature label."""
    return int(round(label * 10)) % 10


def seven_segment_hamming(label_a: float, label_b: float):
    """Return standard seven-segment Hamming distance for same integer degrees."""
    if int(label_a) != int(label_b):
        return None
    digit_a = tenths_digit(label_a)
    digit_b = tenths_digit(label_b)
    return len(SEGMENT_PATTERNS[digit_a] ^ SEGMENT_PATTERNS[digit_b])


def pearson_correlation(values_a, values_b):
    """Calculate Pearson r without third-party dependencies."""
    if len(values_a) != len(values_b) or len(values_a) < 2:
        return None
    mean_a = sum(values_a) / len(values_a)
    mean_b = sum(values_b) / len(values_b)
    centered_a = [value - mean_a for value in values_a]
    centered_b = [value - mean_b for value in values_b]
    sum_a = sum(value * value for value in centered_a)
    sum_b = sum(value * value for value in centered_b)
    if sum_a == 0 or sum_b == 0:
        return None
    covariance = sum(a * b for a, b in zip(centered_a, centered_b))
    return covariance / (sum_a * sum_b) ** 0.5


def write_pairwise_report(
    profiles,
    same_integer=True,
    output=sys.stdout,
    summary_output=sys.stderr,
):
    """Write all selected pairwise comparisons as machine-readable CSV."""
    writer = csv.writer(output)
    writer.writerow([
        "capture_a",
        "temperature_a_c",
        "capture_b",
        "temperature_b_c",
        "similarity_pct",
        "exact_state_pct",
        "different_phase_bins",
        "changed_channels_pct",
        "phase_shift_bins",
        "tenths_digit_a",
        "tenths_digit_b",
        "seven_segment_hamming",
        "weighted_wire_hamming",
    ])

    pair_count = 0
    segment_distances = []
    wire_distances = []
    for index, (label_a, name_a, profile_a) in enumerate(profiles):
        for label_b, name_b, profile_b in profiles[index + 1:]:
            if same_integer and int(label_a) != int(label_b):
                continue
            match = decoder.compare_profiles(profile_a, profile_b)
            metrics = decoder.profile_difference_metrics(
                profile_a, profile_b, match
            )
            channels = ";".join(
                f"CH{bit + 1}={percentage:.1f}%"
                for bit, percentage in enumerate(metrics["channel_percentages"])
                if percentage >= 0.05
            )
            segment_distance = seven_segment_hamming(label_a, label_b)
            wire_distance = sum(metrics["channel_percentages"]) / 100.0
            digit_a = tenths_digit(label_a)
            digit_b = tenths_digit(label_b)
            writer.writerow([
                name_a,
                f"{label_a:.1f}",
                name_b,
                f"{label_b:.1f}",
                f"{match['similarity'] * 100:.2f}",
                f"{match['exact'] * 100:.2f}",
                metrics["differing_bins"],
                channels,
                metrics["shift"],
                digit_a if segment_distance is not None else "",
                digit_b if segment_distance is not None else "",
                segment_distance if segment_distance is not None else "",
                f"{wire_distance:.4f}",
            ])
            if segment_distance is not None:
                segment_distances.append(segment_distance)
                wire_distances.append(wire_distance)
            pair_count += 1

    correlation = pearson_correlation(wire_distances, segment_distances)
    if summary_output is not None and correlation is not None:
        print(
            "Exploratory same-integer tenths comparison: "
            f"Pearson r={correlation:.3f} "
            f"from {len(segment_distances)} capture pairs "
            "(weighted changed-wire count vs standard 7-segment Hamming distance).",
            file=summary_output,
        )
        print(
            "This is a small-sample correlation, not a segment decoder or proof "
            "of the physical wiring.",
            file=summary_output,
        )
    return pair_count


def main():
    parser = argparse.ArgumentParser(
        description=(
            "Phase-align labeled STC1000 captures and report per-channel "
            "differences. By default, compare only captures with the same "
            "integer-degree label."
        )
    )
    parser.add_argument(
        "--calibration-dir",
        type=Path,
        default=Path(__file__).resolve().parent,
        help="Directory containing stc1000_capture_<whole>_<tenths>.csv files",
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help="Also compare captures with different integer-degree labels",
    )
    args = parser.parse_args()

    profiles = load_profiles(args.calibration_dir)
    if len(profiles) < 2:
        print(
            "Error: at least two valid labeled captures are required.",
            file=sys.stderr,
        )
        return 2

    pair_count = write_pairwise_report(
        profiles,
        same_integer=not args.all,
    )
    if pair_count == 0:
        print(
            "Error: no capture pairs matched the selected comparison scope.",
            file=sys.stderr,
        )
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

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


def write_pairwise_report(profiles, same_integer=True, output=sys.stdout):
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
    ])

    pair_count = 0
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
            ])
            pair_count += 1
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

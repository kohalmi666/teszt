#!/usr/bin/env python3
"""Leave-one-out nearest-reference audit for labeled STC1000 captures.

This is a validation diagnostic, not a temperature decoder. Each capture is
removed from the reference set before its nearest remaining waveform is found.
"""

from __future__ import annotations

import argparse
import csv
import statistics
import sys
from pathlib import Path

import stc1000_pairwise as pairwise
import stc1000_decoder as decoder


def leave_one_out_rows(profiles):
    """Return one nearest-reference result for each held-out capture."""
    if len(profiles) < 2:
        raise ValueError("at least two labeled captures are required")

    rows = []
    for held_index, (held_label, held_name, held_profile) in enumerate(profiles):
        candidates = []
        for ref_index, (ref_label, ref_name, ref_profile) in enumerate(profiles):
            if held_index == ref_index:
                continue
            match = decoder.compare_profiles(held_profile, ref_profile)
            candidates.append({
                "reference_label": ref_label,
                "reference_name": ref_name,
                "similarity": match["similarity"],
                "exact": match["exact"],
                "shift": match["shift"],
            })

        candidates.sort(
            key=lambda item: (item["similarity"], item["exact"]),
            reverse=True,
        )
        best = candidates[0]
        second_similarity = (
            candidates[1]["similarity"] if len(candidates) > 1 else None
        )
        rows.append({
            "held_label": held_label,
            "held_name": held_name,
            "reference_label": best["reference_label"],
            "reference_name": best["reference_name"],
            "similarity": best["similarity"],
            "exact": best["exact"],
            "reference_gap": abs(held_label - best["reference_label"]),
            "same_integer": int(held_label) == int(best["reference_label"]),
            "similarity_margin": (
                best["similarity"] - second_similarity
                if second_similarity is not None else None
            ),
            "shift": best["shift"],
        })
    return rows


def write_report(profiles, output=sys.stdout, summary_output=sys.stderr):
    """Write the leave-one-out nearest-reference audit as CSV."""
    rows = leave_one_out_rows(profiles)
    writer = csv.writer(output)
    writer.writerow([
        "held_out_capture",
        "held_out_temperature_c",
        "nearest_reference_capture",
        "nearest_reference_temperature_c",
        "similarity_pct",
        "exact_state_pct",
        "absolute_reference_gap_c",
        "same_integer_degree",
        "similarity_margin_pct",
        "phase_shift_bins",
    ])
    for row in rows:
        writer.writerow([
            row["held_name"],
            f'{row["held_label"]:.1f}',
            row["reference_name"],
            f'{row["reference_label"]:.1f}',
            f'{row["similarity"] * 100:.2f}',
            f'{row["exact"] * 100:.2f}',
            f'{row["reference_gap"]:.1f}',
            "yes" if row["same_integer"] else "no",
            "" if row["similarity_margin"] is None
            else f'{row["similarity_margin"] * 100:.2f}',
            row["shift"],
        ])

    labels = [row["held_label"] for row in rows]
    exact_label_matches = sum(
        row["held_label"] == row["reference_label"] for row in rows
    )
    same_integer_matches = sum(row["same_integer"] for row in rows)
    gaps = [row["reference_gap"] for row in rows]
    similarities = [row["similarity"] * 100 for row in rows]
    if summary_output is not None:
        print(
            f"Leave-one-out nearest-reference audit: {len(rows)} held-out captures.",
            file=summary_output,
        )
        print(
            f"Same integer-degree reference: {same_integer_matches}/{len(rows)}.",
            file=summary_output,
        )
        print(
            f"Exact filename-label reference: {exact_label_matches}/{len(rows)}.",
            file=summary_output,
        )
        print(
            "Absolute gap to nearest available reference label: "
            f"mean {statistics.mean(gaps):.2f} °C, "
            f"median {statistics.median(gaps):.2f} °C.",
            file=summary_output,
        )
        print(
            "Nearest-reference similarity: "
            f"median {statistics.median(similarities):.2f}%.",
            file=summary_output,
        )
        print(
            "WARNING: reference-label gap is not a predicted temperature error. "
            "Nearest-template similarity does not validate continuous decoding.",
            file=summary_output,
        )
    return rows


def main():
    parser = argparse.ArgumentParser(
        description=(
            "Audit how well each labeled STC1000 capture matches the remaining "
            "reference set when that capture is held out."
        )
    )
    parser.add_argument(
        "--calibration-dir",
        type=Path,
        default=Path(__file__).resolve().parent,
        help="Directory containing stc1000_capture_<whole>_<tenths>.csv files",
    )
    args = parser.parse_args()

    profiles = pairwise.load_profiles(args.calibration_dir)
    if len(profiles) < 2:
        print(
            "Error: at least two valid labeled captures are required.",
            file=sys.stderr,
        )
        return 2
    write_report(profiles)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

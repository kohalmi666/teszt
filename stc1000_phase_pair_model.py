#!/usr/bin/env python3
"""Fold STC1000 seven-channel captures and annotate masks with the known LED-pair model.

The model is conditional: CH columns contain logic levels only, not GPIO direction
or high-impedance state. A predicted LED label means that its known HIGH->LOW
pair is present in the mask if HIGH/LOW levels correspond to source/sink roles.
Most pairs originate from earlier pair scans; the CH5->CH3 and CH5->CH4 pairs
were added from later direct optical tests (repeated and duty-dependent).
It is not a complete or universal optical decode.
"""
from __future__ import annotations

import argparse
import csv
from collections import Counter, defaultdict
from pathlib import Path

# CH1..CH7 = GPIO {6, 7, 0, 1, 10, 20, 21}
CHANNEL_GPIO = (6, 7, 0, 1, 10, 20, 21)
KNOWN_PAIRS = {
    (6, 7): "AUX2",
    (7, 6): "AUX1",
    (7, 0): "unit_degree",
    (7, 1): "D1_dp",
    (0, 1): "D2_dp",
    (0, 20): "D2_b",
    (0, 21): "D1_e",
    (1, 0): "D3_f",
    (1, 20): "D2_a",
    (1, 21): "D1_b",
    (20, 0): "D2_g",
    (20, 1): "D2_f",
    (20, 21): "D1_a",
    (21, 0): "D1_c",
    (21, 1): "D1_g",
    (21, 20): "D1_f",
    (7, 20): "D2_d",
    (0, 7): "AUX3",
    (1, 7): "D3_e",
    (21, 7): "D3_d",
    # Direct optical confirmation, 2026-12-02:
    # CH5/GPIO10 HIGH -> CH3/GPIO0 LOW lights D1_c.
    # CH5/GPIO10 HIGH -> CH4/GPIO1 LOW lights D1_g.
    (10, 0): "D1_c",
    (10, 1): "D1_g",
}
SCAN_CHANNELS = tuple(range(7))  # CH1..CH7, including CH5/GPIO10.


def load_masks(path: Path) -> tuple[list[float], list[int]]:
    times: list[float] = []
    masks: list[int] = []
    with path.open("r", encoding="utf-8-sig", newline="") as handle:
        reader = csv.DictReader(handle)
        required = ["Time_us", *(f"CH{i}" for i in range(1, 8))]
        if not reader.fieldnames or any(name not in reader.fieldnames for name in required):
            raise ValueError(f"{path}: expected columns {', '.join(required)}")
        for line_no, row in enumerate(reader, start=2):
            try:
                times.append(float(row["Time_us"]))
                mask = 0
                for bit in range(7):
                    value = int(float(row[f"CH{bit + 1}"]))
                    if value not in (0, 1):
                        raise ValueError(f"CH{bit + 1}={value}, expected 0 or 1")
                    mask |= value << bit
                masks.append(mask)
            except (TypeError, ValueError) as exc:
                raise ValueError(f"{path}:{line_no}: {exc}") from exc
    if len(masks) < 100:
        raise ValueError(f"{path}: too few samples ({len(masks)})")
    return times, masks


def predicted_labels(mask: int) -> list[str]:
    active: set[str] = set()
    for source_index in SCAN_CHANNELS:
        if not (mask & (1 << source_index)):
            continue
        source_gpio = CHANNEL_GPIO[source_index]
        for sink_index in SCAN_CHANNELS:
            if source_index == sink_index or mask & (1 << sink_index):
                continue
            sink_gpio = CHANNEL_GPIO[sink_index]
            label = KNOWN_PAIRS.get((source_gpio, sink_gpio))
            if label:
                active.add(label)
    return sorted(active)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--period-us", type=float, required=True,
                        help="scan period previously estimated for this capture")
    parser.add_argument("--bins", type=int, default=80)
    args = parser.parse_args()
    if args.period_us <= 0 or args.bins < 1:
        parser.error("--period-us and --bins must be positive")

    times, masks = load_masks(args.capture)
    mask_counts = Counter(masks)
    print(f"Capture: {args.capture}")
    print(f"Samples: {len(masks)}; duration: {times[-1] - times[0]:.1f} us")
    print(f"Distinct masks: {len(mask_counts)}")
    print("Most common masks (mask, count, percent, known-pair LED prediction):")
    for mask, count in mask_counts.most_common(16):
        labels = ", ".join(predicted_labels(mask)) or "(no known pair)"
        print(f"  0x{mask:02X} {count:6d} {100 * count / len(masks):6.2f}%  {labels}")

    phase_counts: list[Counter[int]] = [Counter() for _ in range(args.bins)]
    for timestamp, mask in zip(times, masks):
        phase = timestamp % args.period_us
        index = min(args.bins - 1, int(phase * args.bins / args.period_us))
        phase_counts[index][mask] += 1

    print("\nPhase-folded modal masks:")
    runs: list[dict[str, int]] = []
    for index, counts in enumerate(phase_counts):
        total = sum(counts.values())
        if not total:
            mask, confidence = 0, 0.0
        else:
            mask, count = counts.most_common(1)[0]
            confidence = count / total
        if runs and runs[-1]["mask"] == mask:
            runs[-1]["end"] = index
            runs[-1]["min_confidence"] = min(runs[-1]["min_confidence"], confidence)
        else:
            runs.append({"start": index, "end": index, "mask": mask,
                         "min_confidence": confidence})
    for run in runs:
        mask = run["mask"]
        labels = ", ".join(predicted_labels(mask)) or "(no known pair)"
        print(
            f"  bins {run['start']:02d}-{run['end']:02d}: "
            f"0x{mask:02X} ({mask:07b}), "
            f"min modal confidence={100 * run['min_confidence']:.1f}% -> {labels}"
        )

    print("\nCaution: these are conditional predictions from logic levels, not proof of")
    print("output direction, Hi-Z state, or actual optical LED illumination.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

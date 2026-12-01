#!/usr/bin/env python3
"""STC1000 seven-wire display capture analyzer.

This is a phase-based signal analyzer and reference matcher. It does NOT yet
claim to decode individual LED segments or guarantee a numeric temperature
from an unseen capture: the CSV files contain pin levels, but not GPIO
direction / high-impedance information.
"""

from __future__ import annotations

import argparse
import csv
import re
import statistics
import sys
from collections import Counter
from pathlib import Path

CHANNELS = [f"CH{i}" for i in range(1, 8)]
LABEL_RE = re.compile(r"^stc1000_capture_(\d+)_(\d+)$")
PHASE_BINS = 80


def load_capture(path: Path):
    """Read one CSV and return timestamps, 7-bit masks, and sample interval."""
    timestamps = []
    masks = []

    with path.open("r", encoding="utf-8-sig", newline="") as handle:
        reader = csv.DictReader(handle)
        if not reader.fieldnames:
            raise ValueError(f"{path}: missing CSV header")

        missing = [name for name in ["Time_us", *CHANNELS] if name not in reader.fieldnames]
        if missing:
            raise ValueError(f"{path}: missing columns: {', '.join(missing)}")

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
                raise ValueError(f"{path}:{line_no}: invalid sample: {exc}") from exc

            timestamps.append(timestamp)
            masks.append(mask)

    if len(masks) < 500:
        raise ValueError(f"{path}: too few samples ({len(masks)})")

    intervals = [b - a for a, b in zip(timestamps, timestamps[1:]) if b > a]
    if not intervals:
        raise ValueError(f"{path}: timestamps are not increasing")

    sample_us = statistics.median(intervals)
    return timestamps, masks, sample_us


def phase_counts(timestamps, masks, period_us, bins=PHASE_BINS):
    """Fold samples into scan-cycle phase bins."""
    counts = [[0] * 128 for _ in range(bins)]
    totals = [0] * bins

    for timestamp, mask in zip(timestamps, masks):
        phase = timestamp % period_us
        index = min(bins - 1, int(phase * bins / period_us))
        counts[index][mask] += 1
        totals[index] += 1

    return counts, totals


def phase_score(timestamps, masks, period_us, bins=PHASE_BINS):
    counts, totals = phase_counts(timestamps, masks, period_us, bins)
    scores = []
    for row, total in zip(counts, totals):
        scores.append(max(row) / total if total else 0.0)
    return statistics.mean(scores)


def estimate_scan_period(timestamps, masks, sample_us):
    """Estimate a repeating scan period using autocorrelation then phase folding."""
    min_lag = max(2, int(round(2500.0 / sample_us)))
    max_lag = min(len(masks) // 4, int(round(6000.0 / sample_us)))

    best_lag = None
    best_match = -1.0
    for lag in range(min_lag, max_lag + 1):
        matches = sum(1 for i in range(len(masks) - lag) if masks[i] == masks[i + lag])
        ratio = matches / (len(masks) - lag)
        if ratio > best_match:
            best_lag = lag
            best_match = ratio

    if best_lag is None:
        raise ValueError("could not find a candidate repeat interval")

    seed = best_lag * sample_us
    # Coarse search around the sample-lag estimate.
    coarse = []
    start = seed - sample_us
    stop = seed + sample_us
    p = start
    while p <= stop + 1e-9:
        coarse.append((phase_score(timestamps, masks, p), p))
        p += 1.0
    coarse_score, coarse_period = max(coarse)

    # Refine the best candidate to 0.1 us.
    fine = []
    p = coarse_period - 1.0
    while p <= coarse_period + 1.000001:
        if p > 0:
            fine.append((phase_score(timestamps, masks, p), p))
        p += 0.1
    fold_score, period_us = max(fine)

    return {
        "period_us": period_us,
        "frequency_hz": 1_000_000.0 / period_us,
        "lag_samples": best_lag,
        "lag_match": best_match,
        "phase_stability": fold_score,
    }


def make_profile(timestamps, masks, period_us, bins=PHASE_BINS):
    counts, totals = phase_counts(timestamps, masks, period_us, bins)
    states = []
    confidence = []

    for row, total in zip(counts, totals):
        if not total:
            states.append(0)
            confidence.append(0.0)
            continue
        state = max(range(128), key=row.__getitem__)
        states.append(state)
        confidence.append(row[state] / total)

    return states, confidence


def bit_count(value):
    return value.bit_count()


def compare_profiles(profile_a, profile_b):
    """Compare two profiles allowing an arbitrary capture-start phase offset."""
    states_a, conf_a = profile_a
    states_b, conf_b = profile_b
    bins = min(len(states_a), len(states_b))

    best = None
    for shift in range(bins):
        weighted_similarity = 0.0
        weighted_exact = 0.0
        total_weight = 0.0

        for phase in range(bins):
            other_phase = (phase + shift) % bins
            weight = min(conf_a[phase], conf_b[other_phase])
            if weight <= 0:
                continue

            a = states_a[phase]
            b = states_b[other_phase]
            similarity = 1.0 - bit_count(a ^ b) / 7.0

            weighted_similarity += weight * similarity
            weighted_exact += weight * (1.0 if a == b else 0.0)
            total_weight += weight

        if total_weight:
            result = {
                "similarity": weighted_similarity / total_weight,
                "exact": weighted_exact / total_weight,
                "shift": shift,
            }
            if best is None or result["similarity"] > best["similarity"]:
                best = result

    return best or {"similarity": 0.0, "exact": 0.0, "shift": 0}


def profile_difference_metrics(profile_a, profile_b, match=None):
    """Summarize confidence-weighted differences by channel after phase alignment."""
    states_a, conf_a = profile_a
    states_b, conf_b = profile_b
    bins = min(len(states_a), len(states_b))
    if match is None:
        match = compare_profiles(profile_a, profile_b)

    changed_weight = [0.0] * 7
    total_weight = 0.0
    differing_bins = 0
    for phase in range(bins):
        other_phase = (phase + match["shift"]) % bins
        weight = min(conf_a[phase], conf_b[other_phase])
        total_weight += weight
        changed = states_a[phase] ^ states_b[other_phase]
        if changed:
            differing_bins += 1
            for bit in range(7):
                if changed & (1 << bit):
                    changed_weight[bit] += weight

    percentages = [
        100.0 * value / total_weight if total_weight else 0.0
        for value in changed_weight
    ]
    return {
        "shift": match["shift"],
        "differing_bins": differing_bins,
        "channel_percentages": percentages,
        "total_weight": total_weight,
    }


def group_circular_differences(differences, bins=PHASE_BINS):
    """Group adjacent phase differences across the cycle boundary."""
    if not differences:
        return []
    by_phase = {item["phase"]: item for item in differences}
    starts = [p for p in by_phase if (p - 1) % bins not in by_phase]
    if not starts:
        starts = [min(by_phase)]
    groups = []
    visited = set()
    for start in sorted(starts):
        if start in visited:
            continue
        group = []
        phase = start
        while phase in by_phase and phase not in visited:
            group.append(by_phase[phase])
            visited.add(phase)
            phase = (phase + 1) % bins
        groups.append(group)
    return groups


def print_profile_diff(profile_a, profile_b, label_a, label_b):
    """Print phase bins and channels that differ after circular alignment."""
    states_a, conf_a = profile_a
    states_b, conf_b = profile_b
    match = compare_profiles(profile_a, profile_b)
    shift = match["shift"]
    bins = min(len(states_a), len(states_b))

    differences = []
    changed_weight = [0.0] * 7
    total_weight = 0.0
    for phase in range(bins):
        other_phase = (phase + shift) % bins
        a = states_a[phase]
        b = states_b[other_phase]
        weight = min(conf_a[phase], conf_b[other_phase])
        total_weight += weight
        if a != b:
            differences.append({
                "phase": phase,
                "a": a,
                "b": b,
                "confidence": weight,
            })
            changed = a ^ b
            for bit in range(7):
                if changed & (1 << bit):
                    changed_weight[bit] += weight

    print(f"Fázisprofil-összehasonlítás: {label_a} <-> {label_b}")
    print(f"  fáziseltolás: {shift}/{bins} fázisrekesz")
    print(f"  bitmintázat-hasonlóság: {match['similarity'] * 100:.1f}%")
    print(f"  pontos állapot-egyezés: {match['exact'] * 100:.1f}%")

    changed_channels = [
        f"CH{bit + 1}: {changed_weight[bit] / total_weight * 100:.1f}%"
        for bit in range(7)
        if changed_weight[bit] > 0 and total_weight > 0
    ]
    if changed_channels:
        print("  eltérő csatornák (konfidenciasúlyozott fázisarány): " + ", ".join(changed_channels))
    else:
        print("  eltérő csatornák: nincs")

    if not differences:
        print("  Nincs eltérő fázisrekesz.")
        return

    print(f"  eltérő fázisrekeszek: {len(differences)}/{bins}")
    for group in group_circular_differences(differences, bins):
        start = group[0]["phase"]
        end = group[-1]["phase"]
        if len(group) == 1:
            phase_range = str(start)
        elif end < start:
            phase_range = f"{start}->{end} (körbefordul)"
        else:
            phase_range = f"{start}-{end}"
        detail = ", ".join(
            f"{item['phase']}:0x{item['a']:02X}->0x{item['b']:02X}"
            f"({item['confidence'] * 100:.0f}%)"
            for item in group
        )
        print(f"    {phase_range}: {detail}")

def label_from_filename(path: Path):
    match = LABEL_RE.match(path.stem)
    if not match:
        return None
    return float(f"{int(match.group(1))}.{int(match.group(2))}")


def compress_profile(states):
    groups = []
    current = states[0]
    length = 1

    for state in states[1:]:
        if state == current:
            length += 1
        else:
            groups.append(f"0x{current:02X}×{length}")
            current = state
            length = 1

    groups.append(f"0x{current:02X}×{length}")
    return " ".join(groups)


def analyze(path: Path, calibration_dir: Path | None, do_match: bool, compare_path: Path | None = None):
    timestamps, masks, sample_us = load_capture(path)
    summary = estimate_scan_period(timestamps, masks, sample_us)
    profile = make_profile(timestamps, masks, summary["period_us"])

    if compare_path is not None:
        compare_timestamps, compare_masks, compare_sample_us = load_capture(compare_path)
        compare_summary = estimate_scan_period(compare_timestamps, compare_masks, compare_sample_us)
        compare_profile = make_profile(
            compare_timestamps, compare_masks, compare_summary["period_us"]
        )
        print_profile_diff(
            profile,
            compare_profile,
            path.name,
            compare_path.name,
        )
        print(
            f"  masik meres ciklusideje: {compare_summary['period_us']:.1f} µs "
            f"({compare_summary['frequency_hz']:.2f} Hz)"
        )

    counts = Counter(masks)
    channel_high = [sum(1 for mask in masks if mask & (1 << bit)) for bit in range(7)]
    channel_duty = [100.0 * count / len(masks) for count in channel_high]
    transitions = Counter(zip(masks, masks[1:]))

    print(f"Fájl: {path}")
    print(f"Minták: {len(masks):,}")
    print(f"Időtartam: {timestamps[-1] - timestamps[0]:.1f} µs")
    print(f"Medián mintaköz: {sample_us:.3f} µs")
    print(f"Egyedi 7 bites állapotok: {len(counts)}")
    print("Csatornánkénti magas szint aránya:")
    for channel, duty in zip(CHANNELS, channel_duty):
        note = " (végig 0)" if duty == 0 else ""
        print(f"  {channel}: {duty:6.2f}%{note}")

    print("Leggyakoribb állapotok (CH1 = bit 0):")
    for mask, count in counts.most_common(12):
        print(f"  0x{mask:02X}  {mask:07b}  {100.0 * count / len(masks):6.2f}%  ({count:,} minta)")

    print("Leggyakoribb állapotátmenetek:")
    for (before, after), count in transitions.most_common(10):
        print(f"  0x{before:02X} → 0x{after:02X}: {count:,}")

    stable_bins = sum(1 for value in profile[1] if value >= 0.90)
    print(
        "Ismétlődő ciklus becslése: "
        f"{summary['period_us']:.1f} µs "
        f"({summary['frequency_hz']:.2f} Hz)"
    )
    print(
        f"Fázismintázat stabilitása: {summary['phase_stability'] * 100:.1f}% "
        f"átlagos módusz-egyezés; {stable_bins}/{PHASE_BINS} fázis legalább 90%-os"
    )
    print("Egy ciklus tömörített fázisprofilja:")
    print(f"  {compress_profile(profile[0])}")

    filename_label = label_from_filename(path)
    if filename_label is not None:
        print(f"Fájlnévből ismert referenciaérték: {filename_label:.1f} °C")

    if not do_match or calibration_dir is None:
        return

    candidates = []
    for candidate in sorted(calibration_dir.glob("stc1000_capture_*.csv")):
        label = label_from_filename(candidate)
        if label is None or candidate.resolve() == path.resolve():
            continue
        try:
            t_ref, m_ref, dt_ref = load_capture(candidate)
            period_ref = estimate_scan_period(t_ref, m_ref, dt_ref)
            ref_profile = make_profile(t_ref, m_ref, period_ref["period_us"])
            match = compare_profiles(profile, ref_profile)
        except (OSError, ValueError) as exc:
            print(f"Figyelem: kihagyott referencia {candidate.name}: {exc}", file=sys.stderr)
            continue

        candidates.append((match["similarity"], match["exact"], label, candidate.name, match["shift"]))

    candidates.sort(reverse=True)
    if not candidates:
        print("Nincs használható, címkézett kalibrációs CSV a megadott mappában.")
        return

    print("Legközelebbi kalibrációs hullámformák (nem garantált hőmérséklet-dekódolás):")
    for similarity, exact, label, name, shift in candidates[:5]:
        print(
            f"  {name}: {label:.1f} °C; "
            f"bitmintázat-hasonlóság {similarity * 100:.1f}%; "
            f"pontos állapot-egyezés {exact * 100:.1f}%; "
            f"fáziseltolás {shift}/{PHASE_BINS}"
        )
    print(
        "FONTOS: a legközelebbi referencia csak hullámforma-hasonlóság. "
        "Ez a prototípus még nem bizonyítja és nem dekódolja külön a kijelző számjegyeit."
    )


def main():
    parser = argparse.ArgumentParser(
        description="STC1000 hétvezetékes kijelződump elemzése és kalibrációs illesztése."
    )
    parser.add_argument("file", type=Path, help="A vizsgálandó CSV-fájl")
    parser.add_argument(
        "--calibration-dir",
        type=Path,
        default=Path(__file__).resolve().parent,
        help="A stc1000_capture_<egész>_<tizedes>.csv kalibrációs fájlok mappája",
    )
    parser.add_argument(
        "--compare",
        type=Path,
        default=None,
        help="Egy masik CSV fazisprofiljaval is hasonlitsa ossze a felvetelt",
    )
    parser.add_argument(
        "--no-match",
        action="store_true",
        help="Csak a jelet elemezze, ne hasonlítsa a kalibrációs fájlokhoz",
    )
    args = parser.parse_args()

    try:
        analyze(args.file, args.calibration_dir, not args.no_match, args.compare)
    except (OSError, ValueError) as exc:
        print(f"Hiba: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Deeper diagnostics for the alternate STC1000 phase-profile group.

This tool distinguishes modal phase-profile similarity from similarity of the
full per-phase raw-state distributions. It does not infer a temperature or
assign GPIO lines to physical LED segments.
"""

from __future__ import annotations

import argparse
import hashlib
import statistics
import sys
from pathlib import Path

import stc1000_decoder as decoder
from stc1000_repeatability import Capture, load_archive, load_reference

ALT_NAMES = {
    "stc1000_capture (2).csv",
    "stc1000_capture (3).csv",
    "stc1000_capture (7).csv",
}
BASELINE_NAME = "stc1000_capture (1).csv"
PROFILE_RESOLUTIONS = (40, 80, 160, 320)


def profile_alignments(profile_a, profile_b):
    """Return all circular alignments, sorted by similarity then exact score."""
    states_a, conf_a = profile_a
    states_b, conf_b = profile_b
    bins = min(len(states_a), len(states_b))
    results = []
    for shift in range(bins):
        total = weighted_similarity = weighted_exact = 0.0
        for phase in range(bins):
            other = (phase + shift) % bins
            weight = min(conf_a[phase], conf_b[other])
            if weight <= 0:
                continue
            a, b = states_a[phase], states_b[other]
            total += weight
            weighted_similarity += weight * (1.0 - (a ^ b).bit_count() / 7.0)
            weighted_exact += weight * (1.0 if a == b else 0.0)
        if total:
            results.append({
                "shift": shift,
                "similarity": weighted_similarity / total,
                "exact": weighted_exact / total,
            })
    return sorted(results, key=lambda x: (-x["similarity"], -x["exact"], x["shift"]))


def phase_distribution_alignments(a: Capture, b: Capture, bins: int = 80):
    """Compare the complete 128-state distribution in every folded phase bin.

    The reported score is 100 * (1 - weighted total-variation distance).
    It is distinct from the modal-state profile score.
    """
    counts_a, totals_a = decoder.phase_counts(
        a.timestamps, a.masks, a.period_us, bins
    )
    counts_b, totals_b = decoder.phase_counts(
        b.timestamps, b.masks, b.period_us, bins
    )
    results = []
    for shift in range(bins):
        weighted_distance = total_weight = 0.0
        for phase in range(bins):
            other = (phase + shift) % bins
            na, nb = totals_a[phase], totals_b[other]
            weight = min(na, nb)
            if not na or not nb or not weight:
                continue
            distance = 0.5 * sum(
                abs(counts_a[phase][mask] / na - counts_b[other][mask] / nb)
                for mask in range(128)
            )
            weighted_distance += weight * distance
            total_weight += weight
        if total_weight:
            results.append({
                "shift": shift,
                "similarity": 1.0 - weighted_distance / total_weight,
                "distance": weighted_distance / total_weight,
            })
    return sorted(results, key=lambda x: (-x["similarity"], x["shift"]))


def mask_text(mask: int) -> str:
    return f"0x{mask:02X}({mask:07b})"


def report_profile_pair(label: str, a: Capture, b: Capture) -> None:
    print(f"\n[{label}] {a.name} <> {b.name}")
    alignments = profile_alignments(a.profile, b.profile)
    if not alignments:
        print("  Nincs hasznalhato fazisillesztes.")
        return

    best = alignments[0]
    tied = [
        item for item in alignments
        if abs(item["similarity"] - best["similarity"]) <= 1e-12
    ]
    print(
        f"  80-bin modal profil: {best['similarity'] * 100:.3f}% bit-hasonlosag, "
        f"{best['exact'] * 100:.3f}% pontos egyezes, shift={best['shift']}"
    )
    print(
        f"  Azonos maximalis hasonlosagu eltolasi jeloltek: {len(tied)}; "
        f"shift-ek: {','.join(str(item['shift']) for item in tied[:20])}"
        + (" ..." if len(tied) > 20 else "")
    )

    states_a, conf_a = a.profile
    states_b, conf_b = b.profile
    differences = []
    for phase in range(min(len(states_a), len(states_b))):
        other = (phase + best["shift"]) % min(len(states_a), len(states_b))
        before, after = states_a[phase], states_b[other]
        if before != after:
            differences.append((phase, before, after, min(conf_a[phase], conf_b[other])))
    changed_bits = [0] * 7
    set_bits = [0] * 7
    clear_bits = [0] * 7
    for _, before, after, _ in differences:
        for bit in range(7):
            old, new = bool(before & (1 << bit)), bool(after & (1 << bit))
            if old != new:
                changed_bits[bit] += 1
                if new:
                    set_bits[bit] += 1
                else:
                    clear_bits[bit] += 1
    print(f"  Eltérő móduszú fazisrekeszek: {len(differences)}/{len(states_a)}")
    if differences:
        print("  Reszletes faziskulonbsegek (fazis, referencia -> vizsgalt, konfidencia):")
        for phase, before, after, confidence in differences:
            toggled = [
                f"CH{bit + 1}:{'0->1' if after & (1 << bit) else '1->0'}"
                for bit in range(7)
                if (before ^ after) & (1 << bit)
            ]
            print(
                f"    {phase:03d}: {mask_text(before)} -> {mask_text(after)} "
                f"({confidence * 100:.1f}%; {','.join(toggled)})"
            )
    print("  Bitvaltasok a fenti fazisrekeszekben:")
    for bit in range(7):
        print(
            f"    CH{bit + 1}: {changed_bits[bit]} valtas "
            f"({set_bits[bit]} 0->1, {clear_bits[bit]} 1->0)"
        )

    distribution = phase_distribution_alignments(a, b)
    if distribution:
        best_distribution = distribution[0]
        ties_distribution = [
            item for item in distribution
            if abs(item["similarity"] - best_distribution['similarity']) <= 1e-12
        ]
        similarity_pct = best_distribution["similarity"] * 100
        distance = best_distribution["distance"]
        shift = best_distribution["shift"]
        print(
            f"  80-bin teljes eloszlas: {similarity_pct:.3f}% "
            f"(TVD={distance:.5f}), shift={shift}, "
            f"holtverseny={len(ties_distribution)}"
        )

    print("  Felbontas-erzekenyseg (40/80/160/320 rekesz):")
    for bins in PROFILE_RESOLUTIONS:
        pa = decoder.make_profile(a.timestamps, a.masks, a.period_us, bins=bins)
        pb = decoder.make_profile(b.timestamps, b.masks, b.period_us, bins=bins)
        candidates = profile_alignments(pa, pb)
        counts_a, totals_a = decoder.phase_counts(
            a.timestamps, a.masks, a.period_us, bins
        )
        counts_b, totals_b = decoder.phase_counts(
            b.timestamps, b.masks, b.period_us, bins
        )
        shared_bins = sum(
            ta > 0 and tb > 0 for ta, tb in zip(totals_a, totals_b)
        )
        avg_samples_a = statistics.mean(totals_a)
        avg_samples_b = statistics.mean(totals_b)
        distribution = phase_distribution_alignments(a, b, bins=bins)
        if candidates:
            top = candidates[0]
            aligned_b = [pb[0][(i + top['shift']) % bins] for i in range(bins)]
            differing_modes = sum(x != y for x, y in zip(pa[0], aligned_b))
            if distribution:
                dist_score = distribution[0]["similarity"] * 100
                dist_value = distribution[0]["distance"]
                dist_shift = distribution[0]["shift"]
                distribution_text = (
                    f"{dist_score:.3f}% (TVD={dist_value:.5f}, shift={dist_shift})"
                )
            else:
                distribution_text = "n/a"
            modal_score = top["similarity"] * 100
            exact_score = top["exact"] * 100
            modal_shift = top["shift"]
            print(
                f"    {bins:3d} bin: modal={modal_score:.3f}%, "
                f"exact={exact_score:.3f}%, shift={modal_shift}, "
                f"eltérő_modusz_bin={differing_modes}, közös_nemüres_bin={shared_bins}/{bins}, "
                f"átlagmintaszám={avg_samples_a:.1f}/{avg_samples_b:.1f}, "
                f"teljes_eloszlás={distribution_text}"
            )


def report_capture_fingerprints(captures: list[Capture]) -> None:
    print("\nNyers mintasorozat-ujjlenyomatok:")
    for capture in captures:
        digest = hashlib.sha256(bytes(capture.masks)).hexdigest()[:16]
        print(
            f"  {capture.name}: SHA256(maskek)={digest}, "
            f"mintak={len(capture.masks)}, periodus={capture.period_us:.2f} us"
        )


def report_extra_capture(captures: list[Capture], reference: Capture) -> None:
    extras = [
        capture for capture in captures
        if capture.name not in ALT_NAMES
        and not capture.name.startswith("stc1000_capture (")
    ]
    for capture in extras:
        metrics = profile_alignments(capture.profile, reference.profile)
        if metrics:
            best = metrics[0]
            distribution = phase_distribution_alignments(capture, reference)
            dist = distribution[0] if distribution else None
            print(f"\nKULON KEZELT ZIP-MEMBER: {capture.name}")
            print(
                f"  21.4-es referenciaprofilhoz: modal={best['similarity'] * 100:.3f}%, "
                f"pontos={best['exact'] * 100:.3f}%, shift={best['shift']}"
            )
            if dist:
                print(
                    f"  Teljes faziseloszlas: {dist['similarity'] * 100:.3f}%, "
                    f"TVD={dist['distance']:.5f}, shift={dist['shift']}"
                )
            print(
                "  A fajlnev szerinti 0.0 C cimke onmagaban nem igazolja a fizikai "
                "homersekletet; ez kulon ZIP-member, nem resze a tiz ismételt 21.4 C meresnek."
            )


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Deep-dive diagnostics for alternate STC1000 phase profiles."
    )
    parser.add_argument("archive", type=Path, nargs="?", default=Path("Downloads.zip"))
    parser.add_argument(
        "--include-substring",
        default="stc1000_capture (",
        help="ZIP member-name filter for the repeated measurements",
    )
    parser.add_argument(
        "--reference",
        type=Path,
        default=Path("stc1000_capture_21_4.csv"),
    )
    parser.add_argument(
        "--compare",
        nargs=2,
        type=Path,
        metavar=("CAPTURE_A", "CAPTURE_B"),
        help="Compare two standalone CSV captures, including full 128-state phase distributions",
    )
    args = parser.parse_args()
    try:
        if args.compare:
            capture_a = load_reference(args.compare[0])
            capture_b = load_reference(args.compare[1])
            report_profile_pair("DIRECT CSV PAIR", capture_a, capture_b)
            return 0

        captures = load_archive(args.archive, include_substring=None)
        reference = load_reference(args.reference)
        by_name = {capture.name: capture for capture in captures}
        repeated = [
            capture for capture in captures
            if args.include_substring in capture.name
        ]
        if len(repeated) != 10:
            raise ValueError(
                f"Expected ten numbered captures, found {len(repeated)}"
            )
        baseline = by_name.get(BASELINE_NAME)
        alternate = [by_name[name] for name in sorted(ALT_NAMES) if name in by_name]
        if baseline is None or len(alternate) != 3:
            raise ValueError("Could not identify baseline (1) and alternate (2),(3),(7) captures")

        print("STC1000 alternate-profile diagnostics")
        print(f"Repeated captures: {len(repeated)}; alternate group: {len(alternate)}")
        print(
            "Alternate capture periods (us): "
            + ", ".join(f"{item.name}={item.period_us:.2f}" for item in alternate)
        )
        report_capture_fingerprints(alternate)

        report_profile_pair("REFERENCE vs ALTERNATE REPRESENTATIVE (2)", reference, alternate[0])
        report_profile_pair("REFERENCE vs ALTERNATE REPEAT (7)", reference, alternate[2])
        report_profile_pair("SAME-CLASS REPEAT 2 vs 3", alternate[0], alternate[1])
        report_profile_pair("SAME-CLASS REPEAT 2 vs 7", alternate[0], alternate[2])
        report_extra_capture(captures, reference)
    except (OSError, ValueError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

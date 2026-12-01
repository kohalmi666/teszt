"""Tests for ZIP-based STC1000 repeatability analysis."""

from __future__ import annotations

import csv
from dataclasses import replace
import tempfile
import unittest
import zipfile
from pathlib import Path

import stc1000_repeatability as repeatability


def make_capture_csv(rows=600, levels=(1, 0, 1, 0, 0, 1, 0)):
    lines = ["Sample,Time_us,CH1,CH2,CH3,CH4,CH5,CH6,CH7"]
    for index in range(rows):
        mask = levels if index % 20 < 10 else tuple(1 - value for value in levels)
        lines.append(
            ",".join([str(index), str(index * 50), *[str(v) for v in mask]])
        )
    return "\n".join(lines) + "\n"


class ParseCaptureTests(unittest.TestCase):
    def test_parse_capture_builds_seven_bit_masks(self):
        capture = repeatability.parse_capture(
            "sample.csv",
            make_capture_csv().encode("utf-8"),
        )
        self.assertEqual(len(capture.masks), 600)
        self.assertEqual(capture.masks[0], 0b0100101)
        self.assertEqual(capture.sample_us, 50.0)
        self.assertGreater(capture.period_us, 0)
        self.assertEqual(len(capture.profile[0]), 80)
        self.assertEqual(len(capture.channel_duty_pct), 7)

    def test_parse_capture_rejects_non_binary_values(self):
        body = make_capture_csv().replace(",1,0,1,0,0,1,0\n", ",2,0,1,0,0,1,0\n", 1)
        with self.assertRaisesRegex(ValueError, "expected 0 or 1"):
            repeatability.parse_capture("bad.csv", body.encode("utf-8"))

    def test_parse_capture_rejects_non_monotonic_timestamps(self):
        rows = make_capture_csv().splitlines()
        fields = rows[3].split(",")
        fields[1] = "0"
        rows[3] = ",".join(fields)
        with self.assertRaisesRegex(ValueError, "strictly increasing"):
            repeatability.parse_capture("bad-time.csv", ("\n".join(rows) + "\n").encode())


class ZipArchiveTests(unittest.TestCase):
    def test_load_archive_reads_all_csv_members_without_extracting(self):
        with tempfile.TemporaryDirectory() as temp_dir:
            archive_path = Path(temp_dir) / "measurements.zip"
            with zipfile.ZipFile(archive_path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
                for index in range(10):
                    archive.writestr(
                        f"capture_{index:02d}.csv",
                        make_capture_csv(levels=(index % 2, 0, 1, 0, 0, 1, 0)),
                    )
                archive.writestr("notes.txt", "not a capture")
            captures = repeatability.load_archive(archive_path)
        self.assertEqual(len(captures), 10)
        self.assertEqual(
            len({capture.name for capture in captures}),
            10,
        )


    def test_load_archive_can_filter_only_new_repeated_measurements(self):
        with tempfile.TemporaryDirectory() as temp_dir:
            archive_path = Path(temp_dir) / "measurements.zip"
            with zipfile.ZipFile(archive_path, "w") as archive:
                for index in range(1, 11):
                    archive.writestr(
                        f"stc1000_capture ({index}).csv",
                        make_capture_csv(),
                    )
                archive.writestr(
                    "stc1000_capture_0_0.csv",
                    make_capture_csv(levels=(0, 0, 0, 1, 0, 0, 0)),
                )
            captures = repeatability.load_archive(
                archive_path,
                include_substring="stc1000_capture (",
            )
        self.assertEqual(len(captures), 10)
        self.assertTrue(all("(" in capture.name for capture in captures))

    def test_load_archive_requires_two_valid_csvs(self):
        with tempfile.TemporaryDirectory() as temp_dir:
            archive_path = Path(temp_dir) / "one.csv.zip"
            with zipfile.ZipFile(archive_path, "w") as archive:
                archive.writestr("only.csv", make_capture_csv())
            with self.assertRaisesRegex(ValueError, "at least two"):
                repeatability.load_archive(archive_path)


class RepeatabilityMetricsTests(unittest.TestCase):
    def test_identical_captures_compare_as_identical(self):
        content = make_capture_csv().encode("utf-8")
        first = repeatability.parse_capture("first.csv", content)
        second = repeatability.parse_capture("second.csv", content)
        metrics = repeatability.compare_capture_profiles(first, second)
        self.assertAlmostEqual(metrics["similarity_pct"], 100.0)
        self.assertAlmostEqual(metrics["exact_pct"], 100.0)
        self.assertEqual(metrics["differing_bins"], 0)
        self.assertEqual(metrics["phase_differences"], [])


    def test_exact_profile_clusters_allow_capture_start_phase_shift(self):
        content = make_capture_csv().encode("utf-8")
        first = repeatability.parse_capture("first.csv", content)
        states, confidence = first.profile
        shifted = replace(
            first,
            name="shifted.csv",
            profile=(
                states[3:] + states[:3],
                confidence[3:] + confidence[:3],
            ),
        )
        changed_states = list(states)
        changed_states[25] ^= 1
        changed = replace(
            first,
            name="changed.csv",
            profile=(changed_states, confidence),
        )
        clusters = repeatability.exact_profile_clusters([first, shifted, changed])
        self.assertEqual(len(clusters), 2)
        self.assertEqual(set(clusters[0]), {"first.csv", "shifted.csv"})
        self.assertEqual(clusters[1], ["changed.csv"])

    def test_report_contains_expected_pair_count(self):
        content = make_capture_csv().encode("utf-8")
        captures = [
            repeatability.parse_capture(f"{index}.csv", content)
            for index in range(4)
        ]
        from io import StringIO
        output = StringIO()
        repeatability.print_repeatability_report(captures, output=output)
        report = output.getvalue()
        self.assertIn("Pairwise comparisons: 6", report)
        self.assertIn("CH7:", report)
        self.assertIn("does not decode a temperature", report)


    def test_reference_comparison_report_mentions_all_replicates(self):
        content = make_capture_csv().encode("utf-8")
        captures = [
            repeatability.parse_capture(f"{index}.csv", content)
            for index in range(3)
        ]
        reference = repeatability.parse_capture("reference.csv", content)
        from io import StringIO
        output = StringIO()
        repeatability.print_reference_comparison(captures, reference, output=output)
        report = output.getvalue()
        self.assertIn("Comparison with calibration reference reference.csv: 3 captures", report)
        self.assertIn("ZIP-to-reference similarity: median=100.00%", report)
        self.assertIn("Phase-profile identical to calibration reference: 3/3", report)



if __name__ == "__main__":
    unittest.main()

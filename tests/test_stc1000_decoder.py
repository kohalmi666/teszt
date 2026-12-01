"""Regression tests for the STC1000 capture analyzer."""

from __future__ import annotations

import sys
import csv
from io import StringIO
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import stc1000_decoder as decoder
import stc1000_pairwise as pairwise
import stc1000_validate as validation


class CircularDifferenceTests(unittest.TestCase):
    def test_adjacent_bins_are_grouped(self):
        differences = [{"phase": phase} for phase in (2, 3, 8)]
        groups = decoder.group_circular_differences(differences, bins=10)
        self.assertEqual([[2, 3], [8]], [
            [item["phase"] for item in group] for group in groups
        ])

    def test_phase_zero_wrap_is_one_group(self):
        differences = [{"phase": phase} for phase in (0, 1, 9)]
        groups = decoder.group_circular_differences(differences, bins=10)
        self.assertEqual([[9, 0, 1]], [
            [item["phase"] for item in group] for group in groups
        ])

    def test_full_cycle_is_one_group(self):
        differences = [{"phase": phase} for phase in range(10)]
        groups = decoder.group_circular_differences(differences, bins=10)
        self.assertEqual([list(range(10))], [
            [item["phase"] for item in group] for group in groups
        ])


class ProfileComparisonTests(unittest.TestCase):
    def test_comparison_is_invariant_to_capture_start_phase(self):
        bins = 80
        states_a = [(i * 37 + i * i * 11) % 128 for i in range(bins)]
        confidence = [1.0] * bins
        shift = 17
        states_b = [0] * bins
        for phase, state in enumerate(states_a):
            states_b[(phase + shift) % bins] = state

        result = decoder.compare_profiles(
            (states_a, confidence),
            (states_b, confidence),
        )
        self.assertAlmostEqual(result["similarity"], 1.0)
        self.assertAlmostEqual(result["exact"], 1.0)
        self.assertEqual(result["shift"], shift)

    def test_empty_confidence_returns_zero_scores(self):
        profile = ([0] * 80, [0.0] * 80)
        result = decoder.compare_profiles(profile, profile)
        self.assertEqual(result["similarity"], 0.0)
        self.assertEqual(result["exact"], 0.0)


class CaptureLoadingTests(unittest.TestCase):
    def write_capture(self, rows, header=None):
        if header is None:
            header = ["Sample", "Time_us", *decoder.CHANNELS]
        content = ",".join(header) + "\n" + "\n".join(",".join(row) for row in rows) + "\n"
        handle = tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", newline="", suffix=".csv", delete=False
        )
        with handle:
            handle.write(content)
        self.addCleanup(Path(handle.name).unlink, missing_ok=True)
        return Path(handle.name)

    def make_rows(self, count=500):
        levels = ["1", "0", "1", "0", "0", "0", "1"]
        return [[str(i), str(i * 50), *levels] for i in range(count)]

    def test_load_capture_preserves_channel_bit_order(self):
        path = self.write_capture(self.make_rows())
        timestamps, masks, sample_us = decoder.load_capture(path)
        self.assertEqual(len(masks), 500)
        self.assertEqual(masks[0], 0b1000101)
        self.assertEqual(timestamps[1], 50.0)
        self.assertEqual(sample_us, 50.0)

    def test_load_capture_rejects_non_binary_channel(self):
        rows = self.make_rows()
        rows[10][5] = "2"
        path = self.write_capture(rows)
        with self.assertRaisesRegex(ValueError, "expected 0 or 1"):
            decoder.load_capture(path)

    def test_load_capture_reports_missing_columns(self):
        path = self.write_capture(
            [["0", "0", "0"]],
            header=["Sample", "Time_us", "CH1"],
        )
        with self.assertRaisesRegex(ValueError, "missing columns"):
            decoder.load_capture(path)


class PairwiseMetricsTests(unittest.TestCase):
    def make_ch4_pair(self):
        states_a = [0] * 80
        states_b = [0] * 80
        states_b[10] = 0x08
        states_b[11] = 0x08
        confidence = [1.0] * 80
        return (states_a, confidence), (states_b, confidence)

    def test_metrics_locate_channel_four_change(self):
        profile_a, profile_b = self.make_ch4_pair()
        match = decoder.compare_profiles(profile_a, profile_b)
        metrics = decoder.profile_difference_metrics(profile_a, profile_b, match)
        self.assertEqual(metrics["differing_bins"], 2)
        self.assertAlmostEqual(metrics["channel_percentages"][3], 2.5)
        self.assertEqual(
            [round(value, 6) for index, value in enumerate(metrics["channel_percentages"]) if index != 3],
            [0.0] * 6,
        )

    def test_pairwise_report_filters_to_same_integer_degree(self):
        profile_a, profile_b = self.make_ch4_pair()
        profiles = [
            (21.8, "stc1000_capture_21_8.csv", profile_a),
            (21.9, "stc1000_capture_21_9.csv", profile_b),
            (22.0, "stc1000_capture_22_0.csv", profile_a),
        ]
        output = StringIO()
        count = pairwise.write_pairwise_report(profiles, same_integer=True, output=output)
        rows = list(csv.reader(StringIO(output.getvalue())))
        self.assertEqual(count, 1)
        self.assertEqual(len(rows), 2)
        self.assertEqual(rows[1][0], "stc1000_capture_21_8.csv")
        self.assertEqual(rows[1][2], "stc1000_capture_21_9.csv")
        self.assertIn("CH4=2.5%", rows[1][7])


    def test_tenths_hamming_uses_standard_seven_segment_patterns(self):
        self.assertEqual(pairwise.seven_segment_hamming(21.8, 21.9), 1)
        self.assertEqual(pairwise.seven_segment_hamming(22.1, 22.4), 2)
        self.assertIsNone(pairwise.seven_segment_hamming(21.8, 22.8))

    def test_pearson_correlation_handles_linear_and_constant_inputs(self):
        self.assertAlmostEqual(
            pairwise.pearson_correlation([1, 2, 3], [2, 4, 6]),
            1.0,
        )
        self.assertIsNone(pairwise.pearson_correlation([1, 1, 1], [2, 3, 4]))
        self.assertIsNone(pairwise.pearson_correlation([1], [2]))

    def test_pairwise_report_includes_segment_distance_columns_without_single_pair_correlation(self):
        profile_a, profile_b = self.make_ch4_pair()
        profiles = [
            (21.8, "stc1000_capture_21_8.csv", profile_a),
            (21.9, "stc1000_capture_21_9.csv", profile_b),
        ]
        output = StringIO()
        summary = StringIO()
        count = pairwise.write_pairwise_report(
            profiles,
            same_integer=True,
            output=output,
            summary_output=summary,
        )
        rows = list(csv.reader(StringIO(output.getvalue())))
        self.assertEqual(count, 1)
        self.assertEqual(rows[1][9:12], ["8", "9", "1"])
        self.assertEqual(summary.getvalue(), "")



class LeaveOneOutValidationTests(unittest.TestCase):
    def test_leave_one_out_never_uses_held_out_capture_as_its_own_reference(self):
        confidence = [1.0] * 80
        profile_a = ([0] * 80, confidence)
        profile_b = ([0] * 79 + [1], confidence)
        profile_c = ([1] * 80, confidence)
        profiles = [
            (21.1, "a.csv", profile_a),
            (21.2, "b.csv", profile_b),
            (22.1, "c.csv", profile_c),
        ]
        rows = validation.leave_one_out_rows(profiles)
        self.assertEqual(len(rows), 3)
        for row in rows:
            self.assertNotEqual(row["held_name"], row["reference_name"])
        self.assertEqual(rows[0]["reference_name"], "b.csv")
        self.assertEqual(rows[1]["reference_name"], "a.csv")
        self.assertEqual(rows[2]["reference_name"], "b.csv")

    def test_validation_report_warns_that_reference_gap_is_not_decoded_error(self):
        confidence = [1.0] * 80
        profiles = [
            (21.1, "a.csv", ([0] * 80, confidence)),
            (21.2, "b.csv", ([1] * 80, confidence)),
        ]
        output = StringIO()
        summary = StringIO()
        rows = validation.write_report(
            profiles, output=output, summary_output=summary
        )
        self.assertEqual(len(rows), 2)
        self.assertIn("absolute_reference_gap_c", output.getvalue())
        self.assertIn("not a predicted temperature error", summary.getvalue())



if __name__ == "__main__":
    unittest.main()

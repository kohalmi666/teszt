"""Tests for the repository-wide STC1000 capture report."""

from __future__ import annotations

import unittest
from pathlib import Path

import stc1000_capture_report as report


class CaptureReportTests(unittest.TestCase):
    def test_filename_label_accepts_v3_suffix(self):
        self.assertEqual(report.filename_label(Path("stc1000_capture_23_3_v3recorder.csv")), 23.3)
        self.assertEqual(report.filename_label(Path("stc1000_capture_22_4_v3.csv")), 22.4)
        self.assertIsNone(report.filename_label(Path("unlabelled.csv")))

    def test_compare_identical_capture_is_perfect(self):
        import stc1000_decoder as decoder
        from stc1000_repeatability import Capture

        timestamps = [float(i) for i in range(160)]
        masks = [0x01 if (i % 80) < 12 else 0x00 for i in range(160)]
        profile = decoder.make_profile(timestamps, masks, 80.0)
        capture = Capture(
            name="same.csv", timestamps=timestamps, masks=masks, sample_us=1.0,
            period_us=80.0, profile=profile, channel_duty_pct=[0.0] * 7,
        )
        result = report.compare_captures(capture, capture)
        self.assertAlmostEqual(result["modal_similarity"], 1.0)
        self.assertAlmostEqual(result["modal_exact"], 1.0)
        self.assertAlmostEqual(result["distribution_similarity"], 1.0)

    def test_multiresolution_contains_expected_bins(self):
        import stc1000_decoder as decoder
        from stc1000_repeatability import Capture

        timestamps = [float(i) for i in range(640)]
        masks = [0x02 if (i % 80) < 15 else 0x00 for i in range(640)]
        profile = decoder.make_profile(timestamps, masks, 80.0)
        capture = Capture(
            name="synthetic.csv", timestamps=timestamps, masks=masks, sample_us=1.0,
            period_us=80.0, profile=profile, channel_duty_pct=[0.0] * 7,
        )
        result = report.multi_resolution(capture, capture)
        self.assertEqual([item["bins"] for item in result], [40, 80, 160, 320])
        for item in result:
            self.assertAlmostEqual(item["modal_similarity"], 1.0)
            self.assertAlmostEqual(item["distribution_similarity"], 1.0)


if __name__ == "__main__":
    unittest.main()

"""Tests for deep STC1000 phase-profile diagnostics."""

from __future__ import annotations

import unittest

import stc1000_profile_diagnostics as diagnostics


class ProfileAlignmentTests(unittest.TestCase):
    def test_alignment_finds_circular_capture_phase_offset(self):
        states_a = [0x01, 0x03, 0x07, 0x0F]
        confidence = [0.9, 0.8, 0.7, 0.9]
        states_b = [0x0F, 0x01, 0x03, 0x07]
        results = diagnostics.profile_alignments(
            (states_a, confidence),
            (states_b, confidence),
        )
        self.assertEqual(results[0]["shift"], 1)
        self.assertAlmostEqual(results[0]["similarity"], 1.0)
        self.assertAlmostEqual(results[0]["exact"], 1.0)

    def test_alignment_reports_all_tied_rotations(self):
        profile_a = ([0x00, 0x00, 0x00, 0x00], [1.0] * 4)
        profile_b = ([0x00, 0x00, 0x00, 0x00], [1.0] * 4)
        results = diagnostics.profile_alignments(profile_a, profile_b)
        best = results[0]["similarity"]
        tied = [item for item in results if item["similarity"] == best]
        self.assertEqual(len(tied), 4)

    def test_alignment_uses_bitwise_similarity_for_changed_masks(self):
        profile_a = ([0x00, 0x01], [1.0, 1.0])
        profile_b = ([0x00, 0x03], [1.0, 1.0])
        results = diagnostics.profile_alignments(profile_a, profile_b)
        self.assertAlmostEqual(results[0]["similarity"], 13.0 / 14.0)
        self.assertAlmostEqual(results[0]["exact"], 0.5)


if __name__ == "__main__":
    unittest.main()

import unittest

from stc1000_status_led_decoder import classify_cool_led


def synthetic_capture(event_starts, duration_us=300_000, sample_us=25):
    timestamps = list(range(0, duration_us + sample_us, sample_us))
    masks = [0] * len(timestamps)
    for start in event_starts:
        first = int(start / sample_us)
        for index in range(first, min(first + 4, len(masks))):
            masks[index] = 0x22
    return timestamps, masks


class CoolLedDetectorTests(unittest.TestCase):
    def test_regular_scan_pulses_are_on(self):
        starts = list(range(2_000, 202_000, 4_000))
        t, m = synthetic_capture(starts, 210_000)
        self.assertEqual(classify_cool_led(t, m)["state"], "ON")

    def test_burst_groups_with_long_gaps_are_blink(self):
        starts = list(range(2_000, 182_000, 4_000))
        starts += list(range(440_000, 684_000, 4_000))
        starts += list(range(938_000, 1_186_000, 4_000))
        t, m = synthetic_capture(starts, 1_250_000)
        self.assertEqual(classify_cool_led(t, m)["state"], "BLINK")

    def test_no_candidate_pulses_in_long_capture_is_off(self):
        t, m = synthetic_capture([], 300_000)
        self.assertEqual(classify_cool_led(t, m)["state"], "OFF")

    def test_short_capture_without_pulses_is_unknown(self):
        t, m = synthetic_capture([], 20_000)
        self.assertEqual(classify_cool_led(t, m)["state"], "UNKNOWN")


if __name__ == "__main__":
    unittest.main()

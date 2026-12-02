#!/usr/bin/env python3
"""Experimental STC1000 Cool LED candidate detector.

Current captures correlate Cool LED activity with mask 0x22 (CH2 + CH6,
with CH1 as bit 0). This is not proof of physical LED wiring. GPIO direction
and Hi-Z information are not recorded.
"""
from __future__ import annotations

import argparse
import csv
import statistics
import sys
from pathlib import Path

COOL_LED_CANDIDATE_MASK = 0x22
MIN_CAPTURE_US_FOR_OFF = 100_000.0
MIN_EVENTS = 4
LONG_GAP_MIN_US = 40_000.0
LONG_GAP_FACTOR = 10.0


def load_capture(path: Path):
    timestamps, masks = [], []
    with path.open("r", encoding="utf-8-sig", newline="") as handle:
        reader = csv.DictReader(handle)
        required = ["Time_us", *(f"CH{i}" for i in range(1, 8))]
        if not reader.fieldnames:
            raise ValueError(f"{path}: missing CSV header")
        missing = [c for c in required if c not in reader.fieldnames]
        if missing:
            raise ValueError(f"{path}: missing columns: {', '.join(missing)}")
        for line_no, row in enumerate(reader, start=2):
            try:
                timestamp = float(row["Time_us"])
                mask = 0
                for bit in range(7):
                    value = int(float(row[f"CH{bit + 1}"]))
                    if value not in (0, 1):
                        raise ValueError(f"CH{bit + 1} must be 0 or 1, got {value}")
                    mask |= value << bit
            except (TypeError, ValueError) as exc:
                raise ValueError(f"{path}:{line_no}: invalid sample: {exc}") from exc
            timestamps.append(timestamp)
            masks.append(mask)
    if len(timestamps) < 2:
        raise ValueError(f"{path}: not enough samples")
    if any(b <= a for a, b in zip(timestamps, timestamps[1:])):
        raise ValueError(f"{path}: Time_us must be strictly increasing")
    return timestamps, masks


def pulse_events(timestamps, masks, mask=COOL_LED_CANDIDATE_MASK):
    """Extract contiguous runs where the complete candidate mask is present."""
    if len(timestamps) != len(masks):
        raise ValueError("timestamps and masks must have equal length")
    events, start = [], None
    for i, value in enumerate(masks):
        if value == mask and start is None:
            start = i
        elif value != mask and start is not None:
            end = i - 1
            events.append({
                "start_us": timestamps[start],
                "end_us": timestamps[end],
                "duration_us": timestamps[end] - timestamps[start],
                "samples": end - start + 1,
            })
            start = None
    if start is not None:
        end = len(masks) - 1
        events.append({
            "start_us": timestamps[start],
            "end_us": timestamps[end],
            "duration_us": timestamps[end] - timestamps[start],
            "samples": end - start + 1,
        })
    return events


def classify_cool_led(timestamps, masks, mask=COOL_LED_CANDIDATE_MASK):
    """Classify pulse cadence as ON, BLINK, OFF, or UNKNOWN."""
    if len(timestamps) < 2:
        return {"state": "UNKNOWN", "reason": "capture too short", "events": []}
    duration = timestamps[-1] - timestamps[0]
    events = pulse_events(timestamps, masks, mask)
    if not events:
        state = "OFF" if duration >= MIN_CAPTURE_US_FOR_OFF else "UNKNOWN"
        return {
            "state": state,
            "reason": "no candidate pulses observed",
            "mask": mask,
            "capture_duration_us": duration,
            "event_count": 0,
            "events": [],
        }
    if len(events) < MIN_EVENTS:
        return {
            "state": "UNKNOWN",
            "reason": f"only {len(events)} pulses; need at least {MIN_EVENTS}",
            "mask": mask,
            "capture_duration_us": duration,
            "event_count": len(events),
            "events": events,
        }

    gaps = [
        float(events[i]["start_us"]) - float(events[i - 1]["start_us"])
        for i in range(1, len(events))
    ]
    baseline_gap = statistics.median(gaps)
    threshold = max(LONG_GAP_MIN_US, baseline_gap * LONG_GAP_FACTOR)
    long_gaps = [gap for gap in gaps if gap > threshold]
    state = "BLINK" if long_gaps else "ON"
    reason = (
        f"{len(long_gaps)} long gap(s) above {threshold:.0f} us"
        if long_gaps
        else "pulses repeat without a long interruption"
    )
    return {
        "state": state,
        "reason": reason,
        "mask": mask,
        "capture_duration_us": duration,
        "event_count": len(events),
        "median_event_gap_us": baseline_gap,
        "long_gap_threshold_us": threshold,
        "long_gap_count": len(long_gaps),
        "median_pulse_width_us": statistics.median(
            float(event["duration_us"]) for event in events
        ),
        "events": events,
        "gaps_us": gaps,
    }


def main():
    parser = argparse.ArgumentParser(
        description="Experimental STC1000 Cool LED candidate pulse analyzer"
    )
    parser.add_argument("csv_file", type=Path)
    parser.add_argument("--mask", type=lambda x: int(x, 0),
                        default=COOL_LED_CANDIDATE_MASK)
    args = parser.parse_args()
    try:
        timestamps, masks = load_capture(args.csv_file)
        result = classify_cool_led(timestamps, masks, args.mask)
    except (OSError, ValueError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
    print(f"File: {args.csv_file}")
    print(f"Candidate mask: 0x{result.get('mask', args.mask):02X}")
    print(f"Candidate state: {result['state']}")
    print(f"Reason: {result['reason']}")
    print(f"Pulse events: {result.get('event_count', 0)}")
    if "median_event_gap_us" in result:
        print(f"Median pulse-start gap: {result['median_event_gap_us']:.1f} us")
        print(f"Long gaps: {result['long_gap_count']}")
        print(f"Median pulse width: {result['median_pulse_width_us']:.1f} us")
    print("CAUTION: waveform candidate only; physical wiring is not proven.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

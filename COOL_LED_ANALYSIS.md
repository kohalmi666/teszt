# Cool LED candidate analysis

## Evidence from the 35.6 °C capture pair

Both CSV files contain 49,152 samples. The 80-bin phase profiles aligned
without a phase shift and yielded 99.73% bit-pattern similarity and 99.05%
exact dominant-state agreement. The only differing dominant phase bin had
0x22 in the Cool ON capture and 0x00 in the Cool BLINK capture.

With CH1 as bit 0, 0x22 means CH2 and CH6 high. This is a strong waveform
correlation, not proof of the physical LED wiring.

The 0x22 runs are short pulses (typically around 100 us) repeated at roughly
4 ms scan intervals. In the BLINK capture, pulse trains are interrupted by
approximately 253–257 ms gaps. The pulse itself does not last 250 ms.

## Experimental detector

The new file stc1000_status_led_decoder.py extracts contiguous exact-mask
runs and classifies their start-to-start intervals as ON, BLINK, OFF, or
UNKNOWN. The default candidate mask is 0x22.

Run from the repository root:

    python stc1000_status_led_decoder.py stc1000_capture_35_6.csv
    python stc1000_status_led_decoder.py stc1000_capture_35_6_v2.csv

Classification is provisional. The recorder samples seven logic levels but
does not store GPIO output direction or Hi-Z state. Collect repeated Cool ON,
BLINK, and OFF captures under otherwise comparable conditions before relying
on this as a definitive LED decoder.

## New direction: C3-driven segment discovery

Proposed experiment: disconnect power from the original controller and use the
ESP32-C3 plus a browser-based step button to apply controlled test patterns,
recording which visible LCD segment responds at each step.

Important: the existing CH1–CH7 captures are not a physical segment map.
They identify seven observed logic channels, but do not reveal the LCD glass
pinout, the COM/SEG assignment, GPIO direction, or Hi-Z behavior. Therefore
we do not yet have a verified segment list or a safe drive sequence.

Before connecting C3 outputs directly, identify the LCD connector/pinout and
the circuit between the original MCU and the LCD. An LCD is normally driven
with alternating polarity / AC waveforms; holding a segment at a fixed DC
level can damage or degrade it. The test firmware should start with all pins
high-impedance, use a current-limited/protected interface, and only apply
validated alternating COM/SEG patterns. Do not assume that removing MCU VCC
isolates its pins electrically.

For visual logging, use a checklist of the front-panel elements (digit
segments a–g and decimal points for each digit, plus each separate icon such
as temperature unit and status indicators). This is a human observation
checklist, not a confirmed electrical segment list. Photograph the display
and label each visible element before attempting automated mapping.

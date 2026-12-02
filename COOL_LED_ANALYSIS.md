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

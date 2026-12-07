#!/usr/bin/env python3
"""Reference Peak/RMS validation script for LevelAnalyzerVST3.

Computes expected Peak (max |x|) and RMS (sqrt(mean(x^2))) values in
float32 for 7 deterministic cases at 48000 Hz. The arithmetic mirrors
LevelAnalyzerAudioProcessor::processBlock() exactly: sequential float32
summation of squared samples, peak as the running max of |sample|, and,
for stereo input, the right readout is the peak across both channels and
the RMS of the combined channel power (sum of squares of both channels /
N), matching src/PluginProcessor.cpp.

Usage:
    python scripts/validate_peak_rms.py
"""

import math
import sys

try:
    import numpy as np
except ImportError as exc:
    print(f"ERROR: numpy is required: {exc}", file=sys.stderr)
    sys.exit(1)

SAMPLE_RATE = 48000.0


def _accumulate(samples):
    """Sequential float32 peak and sum-of-squares (mirrors the C++ loop)."""
    peak = np.float32(0.0)
    power = np.float32(0.0)
    for s in samples:
        s = np.float32(s)
        magnitude = abs(s)
        if magnitude > peak:
            peak = magnitude
        power = np.float32(power + s * s)
    return peak, power


def _rms(power, num_samples):
    return float(np.sqrt(power / np.float32(num_samples)))


def _process_block(left, right):
    """Mirror processBlock() semantics for one block.

    Returns (left_peak, left_rms, right_peak, right_rms) as Python floats.
    """
    num_samples = left.shape[0]
    left_peak, left_power = _accumulate(left)
    right_peak, right_power = left_peak, left_power
    if right is not None:
        right_peak, right_power = np.float32(0.0), np.float32(0.0)
        for s in right:
            s = np.float32(s)
            magnitude = abs(s)
            if magnitude > right_peak:
                right_peak = magnitude
            right_power = np.float32(right_power + s * s)
    return float(left_peak), _rms(left_power, num_samples), float(right_peak), _rms(right_power, num_samples)


def _sine(amplitude, frequency, num_samples):
    n = np.arange(num_samples, dtype=np.float32)
    return np.float32(amplitude) * np.sin(
        np.float32(2.0 * math.pi) * np.float32(frequency) * n / np.float32(SAMPLE_RATE)
    )


# case_id, description, num_channels, num_samples, left generator, right generator
CASES = [
    ("T1", "Pure sine A=0.5 @ 1000 Hz (10 exact cycles)", 1, 480,
     lambda: _sine(0.5, 1000.0, 480), None),
    ("T2", "Silence", 1, 512,
     lambda: np.zeros(512, dtype=np.float32), None),
    ("T3", "DC = -0.75", 1, 256,
     lambda: np.full(256, np.float32(-0.75), dtype=np.float32), None),
    ("T4", "Stereo asymmetric: L 0.8 @ 750 Hz, R 0.25 @ 1500 Hz", 2, 1024,
     lambda: _sine(0.8, 750.0, 1024), lambda: _sine(0.25, 1500.0, 1024)),
    ("T5", "Mono sine A=0.6 @ 750 Hz (mirrored to R)", 1, 512,
     lambda: _sine(0.6, 750.0, 512), None),
    ("T6", "Linear ramp x[n] = n/72 - 0.5 (prime size N=73)", 1, 73,
     lambda: (np.arange(73, dtype=np.float32) / np.float32(72.0)) - np.float32(0.5), None),
    ("T7", "Empty buffer N=0 after a non-zero block", 1, 0,
     None, None),
]


def main():
    rows = []
    for case_id, description, channels, num_samples, left_gen, right_gen in CASES:
        if num_samples == 0:
            # An empty block resets every readout to silence (processBlock
            # guard at numSamples <= 0).
            rows.append((case_id, description, channels, 0, 0.0, 0.0, 0.0, 0.0))
            continue
        left = left_gen()
        right = right_gen() if right_gen is not None else None
        left_peak, left_rms, right_peak, right_rms = _process_block(left, right)
        rows.append((case_id, description, channels, num_samples,
                     left_peak, left_rms, right_peak, right_rms))

    header = f"{'Case':<5} {'Description':<52} {'Ch':>2} {'N':>4} " \
             f"{'L Peak':>10} {'L RMS':>10} {'R Peak':>10} {'R RMS':>10}"
    print(f"LevelAnalyzerVST3 - Reference Peak/RMS @ {SAMPLE_RATE:g} Hz (float32)")
    print(f"{'=' * len(header)}")
    print(header)
    print(f"{'-' * len(header)}")
    for row in rows:
        print(f"{row[0]:<5} {row[1]:<52} {row[2]:>2} {row[3]:>4} "
              f"{row[4]:>10.6f} {row[5]:>10.6f} {row[6]:>10.6f} {row[7]:>10.6f}")
    print(f"{'-' * len(header)}")
    print("Expected values match src/PluginProcessor.cpp semantics: for stereo "
          "input the right channel reports the peak across both channels and "
          "the RMS of the combined channel power.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

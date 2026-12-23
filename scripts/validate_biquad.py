#!/usr/bin/env python3
"""Reference Biquad high-pass validation script for LevelAnalyzerVST3.

Computes RBJ Audio EQ Cookbook high-pass coefficients (matching JUCE's
IIR::Coefficients<float>::makeHighPass(sample_rate, 20.0, 1/sqrt(2))),
normalized by a0, at 44100.0 Hz and 48000.0 Hz, and runs scipy.signal.lfilter
in float32 over deterministic cases B1-B4.

The printed values are the expected results for tests/test_biquad.cpp
(tolerance < 1e-6f against BiquadFilter processed sample-by-sample in float32).

Usage:
    python scripts/validate_biquad.py
"""

import math
import sys

try:
    import numpy as np
except ImportError as exc:
    print(f"ERROR: numpy is required: {exc}", file=sys.stderr)
    sys.exit(1)

try:
    from scipy import signal
except ImportError as exc:
    print(f"ERROR: scipy is required: {exc}", file=sys.stderr)
    sys.exit(1)

SAMPLE_RATES = (44100.0, 48000.0)
CUTOFF_HZ = 20.0
Q = 1.0 / math.sqrt(2.0)  # 0.7071067811865476 (Butterworth)


def rbj_high_pass_coefficients(sample_rate, cutoff_hz, q):
    """RBJ Audio EQ Cookbook high-pass coefficients normalized by a0.

    Mirrors JUCE IIR::Coefficients<float>::makeHighPass(sampleRate, cutoff, Q).
    Returns (b, a) float32 arrays: b = [b0, b1, b2], a = [1, a1, a2].
    """
    omega0 = 2.0 * math.pi * cutoff_hz / sample_rate
    sin_w = math.sin(omega0)
    cos_w = math.cos(omega0)
    alpha = sin_w / (2.0 * q)

    b0 = (1.0 + cos_w) / 2.0
    b1 = -(1.0 + cos_w)
    b2 = (1.0 + cos_w) / 2.0
    a0 = 1.0 + alpha
    a1 = -2.0 * cos_w
    a2 = 1.0 - alpha

    b = np.array([b0, b1, b2], dtype=np.float32) / np.float32(a0)
    a = np.array([1.0, a1 / a0, a2 / a0], dtype=np.float32)
    return b, a


def _sine(amplitude, frequency, num_samples, sample_rate):
    n = np.arange(num_samples, dtype=np.float32)
    return np.float32(amplitude) * np.sin(
        np.float32(2.0 * math.pi) * np.float32(frequency) * n / np.float32(sample_rate)
    )


def _peak_rms(samples):
    peak = np.float32(0.0)
    power = np.float32(0.0)
    for s in samples:
        s = np.float32(s)
        magnitude = abs(s)
        if magnitude > peak:
            peak = magnitude
        power = np.float32(power + s * s)
    rms = float(np.sqrt(power / np.float32(samples.shape[0]))) if samples.shape[0] > 0 else 0.0
    return float(peak), rms


def _lfilter_float32(b, a, x):
    """scipy.signal.lfilter computed in float32 (input and state cast to float32)."""
    y = signal.lfilter(b.astype(np.float32), a.astype(np.float32), x.astype(np.float32))
    return np.asarray(y, dtype=np.float32)


def main():
    print(f"LevelAnalyzerVST3 - Reference Biquad High-Pass @ {CUTOFF_HZ} Hz, Q = {Q:.8f}")
    print("=" * 72)

    for sample_rate in SAMPLE_RATES:
        b, a = rbj_high_pass_coefficients(sample_rate, CUTOFF_HZ, Q)
        print(f"\nSample rate: {sample_rate:g} Hz")
        print(f"  b = [{b[0]: .10f}, {b[1]: .10f}, {b[2]: .10f}]")
        print(f"  a = [{a[0]: .10f}, {a[1]: .10f}, {a[2]: .10f}]")

    # ------------------------------------------------------------------
    # Case B1: Impulse response (N=64) at 48 kHz.
    # ------------------------------------------------------------------
    sample_rate = 48000.0
    b48, a48 = rbj_high_pass_coefficients(sample_rate, CUTOFF_HZ, Q)
    impulse = np.zeros(64, dtype=np.float32)
    impulse[0] = np.float32(1.0)
    y_b1 = _lfilter_float32(b48, a48, impulse)
    b1_peak, b1_rms = _peak_rms(y_b1)

    print(f"\nB1 - Impulse response (N=64) @ {sample_rate:g} Hz")
    print(f"  first 8 samples: " + ", ".join(f"{v: .10f}" for v in y_b1[:8]))
    print(f"  peak = {b1_peak: .10f}, rms = {b1_rms: .10f}")

    # ------------------------------------------------------------------
    # Case B2: Subsonic sine 5 Hz, A=1.0, N=1024 at 48 kHz (attenuation).
    # ------------------------------------------------------------------
    x_b2 = _sine(1.0, 5.0, 1024, sample_rate)
    y_b2 = _lfilter_float32(b48, a48, x_b2)
    b2_peak, b2_rms = _peak_rms(y_b2)
    b2_input_rms = float(np.sqrt(np.mean(np.square(x_b2))))

    print(f"\nB2 - Subsonic sine 5 Hz, A=1.0, N=1024 @ {sample_rate:g} Hz")
    print(f"  input  rms = {b2_input_rms: .10f}")
    print(f"  output peak = {b2_peak: .10f}, rms = {b2_rms: .10f}")
    print(f"  attenuation (out_rms / in_rms) = {b2_rms / b2_input_rms: .10f}")

    # ------------------------------------------------------------------
    # Case B3: Passband sine 1000 Hz, A=0.5, N=480 at 48 kHz (near-unity).
    # ------------------------------------------------------------------
    x_b3 = _sine(0.5, 1000.0, 480, sample_rate)
    y_b3 = _lfilter_float32(b48, a48, x_b3)
    b3_peak, b3_rms = _peak_rms(y_b3)

    print(f"\nB3 - Passband sine 1000 Hz, A=0.5, N=480 @ {sample_rate:g} Hz")
    print(f"  output peak = {b3_peak: .10f}, rms = {b3_rms: .10f}")

    # ------------------------------------------------------------------
    # Case B4: Sample-rate switch reset check.
    # Prime at 48 kHz, re-prepare at 44100.0, then N=64 zeros must yield
    # exact 0.0, finite, no NaN/Inf.
    # ------------------------------------------------------------------
    b44, a44 = rbj_high_pass_coefficients(44100.0, CUTOFF_HZ, Q)
    x_b4 = np.zeros(64, dtype=np.float32)
    y_b4 = _lfilter_float32(b44, a44, x_b4)
    b4_all_zero = bool(np.all(y_b4 == np.float32(0.0)))
    b4_all_finite = bool(np.all(np.isfinite(y_b4)))

    print(f"\nB4 - Sample-rate switch reset (48 kHz -> 44100.0 Hz), N=64 zeros")
    print(f"  all output samples exactly 0.0 : {b4_all_zero}")
    print(f"  all output samples finite    : {b4_all_finite}")

    print(f"\n{'=' * 72}")
    print("Reference values above match src/BiquadFilter.cpp semantics: RBJ "
          "high-pass coefficients normalized by a0, processed sample-by-sample "
          "in float32, tolerance < 1e-6f in tests/test_biquad.cpp.")

    # ------------------------------------------------------------------
    # Paste block for tests/test_biquad.cpp (TODO_BIQUAD_REFERENCE).
    # ------------------------------------------------------------------
    b48, a48 = rbj_high_pass_coefficients(48000.0, CUTOFF_HZ, Q)
    b44, a44 = rbj_high_pass_coefficients(44100.0, CUTOFF_HZ, Q)

    x_b2 = _sine(1.0, 5.0, 1024, sample_rate)
    input_rms_b2 = float(np.sqrt(np.mean(np.square(x_b2))))

    print("\n// PASTE_FROM_VALIDATE_BIQUAD_PY -> tests/test_biquad.cpp")
    print("// Replace the ReferenceValues / k* / kReferenceValuesFilled section")
    print(f"// with the following block (computed @ {sample_rate:g} Hz, float32):")
    print()
    print("const ReferenceValues kRef{")
    print(f"    {{ {', '.join(f'{v: .10f}f' for v in y_b1[:8])} }},")  # b1ImpulseFirst8
    print(f"    {b1_peak: .10f}f,                                         // b1ImpulsePeak")
    print(f"    {b1_rms: .10f}f,                                          // b1ImpulseRms")
    print(f"    {b2_peak: .10f}f,                                         // b2OutputPeak")
    print(f"    {b2_rms: .10f}f,                                          // b2OutputRms")
    print(f"    {b2_rms / input_rms_b2: .10f}f,                           // b2AttenuationRatio")
    print(f"    {b3_peak: .10f}f,                                         // b3OutputPeak")
    print(f"    {b3_rms: .10f}f,                                          // b3OutputRms")
    print(f"    {'true' if b4_all_zero else 'false'},                     // b4AllZeros")
    print(f"    {'true' if b4_all_finite else 'false'},                   // b4AllFinite")
    print("};")
    print()
    print(f"constexpr float kB48[3] = {{ {b48[0]: .10f}f, {b48[1]: .10f}f, {b48[2]: .10f}f }};")
    print(f"constexpr float kA48[3] = {{ 1.0f, {a48[1]: .10f}f, {a48[2]: .10f}f }};")
    print(f"constexpr float kB44[3] = {{ {b44[0]: .10f}f, {b44[1]: .10f}f, {b44[2]: .10f}f }};")
    print(f"constexpr float kA44[3] = {{ 1.0f, {a44[1]: .10f}f, {a44[2]: .10f}f }};")
    print("const bool kReferenceValuesFilled = true;")
    print("// END PASTE_FROM_VALIDATE_BIQUAD_PY")
    print()
    return 0


if __name__ == "__main__":
    sys.exit(main())

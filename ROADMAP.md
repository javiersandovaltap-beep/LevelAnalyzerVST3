# ROADMAP - LevelAnalyzerVST3 (12 Weeks, Dec 2026 - Feb 2027)

Goal: Build, numerically validate, and package a real-time Peak/RMS VST3 Audio Level Analyzer with Biquad conditioning and release ballistics in C++20 / JUCE / CMake, tested in FL Studio 24.

## Month 1 (Dec 2026): CMake Pipeline, FL Studio 24 & Peak/RMS Engine
- Week 1 (Dec 1-7): CMake >= 3.22 setup (VST3 + Standalone), CLAUDE.md governance, pass-through skeleton verified in FL Studio 24.
- Week 2 (Dec 8-14): Real-time Peak and RMS calculation per block in processBlock(), supporting variable buffer sizes (FL Studio 24).
- Week 3 (Dec 15-21): [Done] Deterministic Python/NumPy reference signal generator in scripts/ + C++ unit tests via ctest (tolerance < 1e-6).
- Week 4 (Dec 22-28): Refactor DSP logic into dedicated RAII class (std::unique_ptr) and resolve all juce_recommended_warning_flags.

## Month 2 (Jan 2027): DSP Conditioning & GUI
- Week 5 (Dec 29-Jan 4): Pre-detector IIR Biquad filter (juce::dsp::IIR::Filter) validated against scipy.signal.
- Week 6 (Jan 5-11): Release ballistics envelope follower + AudioProcessorValueTreeState (APVTS) with parameter smoothing and .flp state persistence.
- Week 7 (Jan 12-18): Custom LevelMeterComponent (juce::Component / juce::Graphics) rendering dBFS bars (-60 to 0 dB) and clip indicator.
- Week 8 (Jan 19-25): Lock-free Audio Thread -> GUI Thread bridge using std::atomic<float> (memory_order_relaxed) and juce::Timer (30-60 Hz).

## Month 3 (Feb 2027): Industrial Diagnostics, Stability & Portfolio
- Week 9 (Jan 26-Feb 1): pluginval validation (strictness >= 5) + AddressSanitizer / ThreadSanitizer checks.
- Week 10 (Feb 2-8): Stress testing in FL Studio 24 (multiple instances, 44.1-96 kHz sample rate switches, 32-2048 buffer sizes, offline rendering).
- Week 11 (Feb 9-15): Release build optimization (juce_recommended_config_flags, juce_recommended_lto_flags, VST3_AUTO_MANIFEST).
- Week 12 (Feb 16-22): Portfolio finalization (/src, /tests, /scripts, /docs ESP32 vs JUCE architecture comparison, CHANGELOG.md, demo GIF).

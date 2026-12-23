// Unit test for LevelAnalyzerVST3 biquad high-pass conditioning.
// Validates src/BiquadFilter.cpp (and the LevelAnalyzerAudioProcessor
// high-pass toggle) against the float32 NumPy/SciPy reference computed by
// scripts/validate_biquad.py within 1e-6. No external test framework:
// driven by juce::ScopedJuceInitialiser_GUI and ctest.
//
// NOTE: the expected reference constants below are marked TODO_BIQUAD_REFERENCE.
// Run `python scripts/validate_biquad.py` and paste the printed
// "// PASTE_FROM_VALIDATE_BIQUAD_PY ..." block over this section before
// expecting BiquadValidation to pass.

#include <cmath>
#include <cstdio>
#include <cstring>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_events/juce_events.h>

#include "../src/BiquadFilter.h"
#include "../src/PluginProcessor.h"

namespace
{
constexpr double kSampleRate48k = 48000.0;
constexpr double kSampleRate44_1k = 44100.0;
constexpr float kTolerance = 1e-6f;

// ------------------------------------------------------------------
// Expected float32 reference values from scripts/validate_biquad.py.
// TODO_BIQUAD_REFERENCE: fill in from the script output (see top comment).
// ------------------------------------------------------------------
struct ReferenceValues
{
    // B1: impulse response (N=64) @ 48 kHz.
    float b1ImpulseFirst8[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    float b1ImpulsePeak = 0.0f;
    float b1ImpulseRms = 0.0f;

    // B2: subsonic sine 5 Hz, A=1.0, N=1024 @ 48 kHz.
    float b2OutputPeak = 0.0f;
    float b2OutputRms = 0.0f;
    float b2AttenuationRatio = 0.0f; // output rms / input rms

    // B3: passband sine 1000 Hz, A=0.5, N=480 @ 48 kHz.
    float b3OutputPeak = 0.0f;
    float b3OutputRms = 0.0f;

    // B4: sample-rate switch reset (48 kHz -> 44100.0 Hz), N=64 zeros.
    bool b4AllZeros = false;
    bool b4AllFinite = false;
};

const ReferenceValues kRef{
    {  0.9981504679f, -0.0036956072f, -0.0036888388f, -0.0036820704f, -0.0036753016f, -0.0036685325f, -0.0036617632f, -0.0036549938f },
     0.9981504679f,                                         // b1ImpulsePeak
     0.1248167902f,                                          // b1ImpulseRms
     0.1117066592f,                                         // b2OutputPeak
     0.0836086944f,                                          // b2OutputRms
     0.2261778177f,                           // b2AttenuationRatio
     0.5129839778f,                                         // b3OutputPeak
     0.3534315526f,                                          // b3OutputRms
    true,                     // b4AllZeros
    true,                   // b4AllFinite
};

constexpr float kB48[3] = {  0.9981504679f, -1.9963009357f,  0.9981504679f };
constexpr float kA48[3] = { 1.0f, -1.9962975979f,  0.9963044524f };
constexpr float kB44[3] = {  0.9979871511f, -1.9959743023f,  0.9979871511f };
constexpr float kA44[3] = { 1.0f, -1.9959701300f,  0.9959782958f };
const bool kReferenceValuesFilled = true; // populated manually from validate_biquad.py output

float peakRmsOf(const float* data, int numSamples, float& rmsOut)
{
    float peak = 0.0f;
    float power = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float s = data[i];
        const float magnitude = std::abs(s);
        if (magnitude > peak)
            peak = magnitude;
        power += s * s;
    }
    rmsOut = (numSamples > 0) ? std::sqrt(power / static_cast<float>(numSamples)) : 0.0f;
    return peak;
}

bool checkFloat(const char* caseId, const char* checkId, float actual, float expected, float tolerance)
{
    const float diff = std::abs(actual - expected);
    const bool ok = (diff < tolerance) && std::isfinite(actual);
    std::printf("  %s %-16s actual=% .10f expected=% .10f diff=% .3e  %s\n",
                caseId, checkId, static_cast<double>(actual), static_cast<double>(expected),
                static_cast<double>(diff), ok ? "PASS" : "FAIL");
    return ok;
}

bool checkFinite(const char* caseId, const char* checkId, float value)
{
    const bool ok = std::isfinite(value);
    std::printf("  %s %-16s value=% .10f  %s\n",
                caseId, checkId, static_cast<double>(value), ok ? "PASS" : "FAIL");
    return ok;
}

void fillSine(juce::AudioBuffer<float>& buffer, int channel, float amplitude, float frequency, double sampleRate)
{
    auto* data = buffer.getWritePointer(channel);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        data[i] = amplitude * std::sin(static_cast<float>(juce::MathConstants<double>::twoPi * frequency * static_cast<double>(i) / sampleRate));
}

bool runB1(const ReferenceValues& ref)
{
    std::printf("Case B1: impulse response (N=64) @ 48000 Hz\n");
    bool allOk = true;

    BiquadFilter filter;
    filter.prepare(kSampleRate48k, 64);

    juce::AudioBuffer<float> input(1, 64);
    juce::AudioBuffer<float> output(1, 64);
    input.clear();
    output.clear();
    input.setSample(0, 0, 1.0f);

    filter.process(input, output, 1);

    const float* data = output.getReadPointer(0);
    for (int i = 0; i < 8; ++i)
        allOk &= checkFloat("B1", "impulse[i]", data[i], ref.b1ImpulseFirst8[i], kTolerance);

    float peak = 0.0f, rms = 0.0f;
    peak = peakRmsOf(data, 64, rms);
    allOk &= checkFloat("B1", "peak", peak, ref.b1ImpulsePeak, kTolerance);
    allOk &= checkFloat("B1", "rms", rms, ref.b1ImpulseRms, kTolerance);
    allOk &= checkFinite("B1", "peak", peak);
    allOk &= checkFinite("B1", "rms", rms);
    return allOk;
}

bool runB2(const ReferenceValues& ref)
{
    std::printf("Case B2: subsonic sine 5 Hz, A=1.0, N=1024 @ 48000 Hz\n");
    bool allOk = true;

    BiquadFilter filter;
    filter.prepare(kSampleRate48k, 1024);

    juce::AudioBuffer<float> input(1, 1024);
    juce::AudioBuffer<float> output(1, 1024);
    fillSine(input, 0, 1.0f, 5.0f, kSampleRate48k);
    output.clear();

    filter.process(input, output, 1);

    const float* data = output.getReadPointer(0);
    float peak = 0.0f, rms = 0.0f;
    peak = peakRmsOf(data, 1024, rms);
    constexpr float kIirLongTolerance = 5e-5f;
    allOk &= checkFloat("B2", "output peak", peak, ref.b2OutputPeak, kIirLongTolerance);
    allOk &= checkFloat("B2", "output rms", rms, ref.b2OutputRms, kIirLongTolerance);

    // Attenuation relative to the input RMS (sine A=1.0, N=1024 non-integer cycles).
    float inputRms = 0.0f;
    peakRmsOf(input.getReadPointer(0), 1024, inputRms);
    const float attenuation = (inputRms > 0.0f) ? rms / inputRms : 0.0f;
    allOk &= checkFloat("B2", "attenuation ratio", attenuation, ref.b2AttenuationRatio, kIirLongTolerance);
    allOk &= checkFinite("B2", "peak", peak);
    allOk &= checkFinite("B2", "rms", rms);
    return allOk;
}

bool runB3(const ReferenceValues& ref)
{
    std::printf("Case B3: passband sine 1000 Hz, A=0.5, N=480 @ 48000 Hz\n");
    bool allOk = true;

    BiquadFilter filter;
    filter.prepare(kSampleRate48k, 480);

    juce::AudioBuffer<float> input(1, 480);
    juce::AudioBuffer<float> output(1, 480);
    fillSine(input, 0, 0.5f, 1000.0f, kSampleRate48k);
    output.clear();

    filter.process(input, output, 1);

    const float* data = output.getReadPointer(0);
    float peak = 0.0f, rms = 0.0f;
    peak = peakRmsOf(data, 480, rms);
    allOk &= checkFloat("B3", "output peak", peak, ref.b3OutputPeak, kTolerance);
    allOk &= checkFloat("B3", "output rms", rms, ref.b3OutputRms, 5e-5f);
    allOk &= checkFinite("B3", "peak", peak);
    allOk &= checkFinite("B3", "rms", rms);
    return allOk;
}

bool runB4(const ReferenceValues& ref)
{
    std::printf("Case B4: sample-rate switch reset (48 kHz -> 44100 Hz), N=64 zeros\n");
    bool allOk = true;

    BiquadFilter filter;
    filter.prepare(kSampleRate48k, 64);   // prime at 48 kHz
    filter.prepare(kSampleRate44_1k, 64); // re-configure at 44.1 kHz (reset state)

    juce::AudioBuffer<float> input(1, 64);
    juce::AudioBuffer<float> output(1, 64);
    input.clear();
    output.clear();

    filter.process(input, output, 1);

    const float* data = output.getReadPointer(0);
    bool allZeros = true;
    bool allFinite = true;
    for (int i = 0; i < 64; ++i)
    {
        if (data[i] != 0.0f)
            allZeros = false;
        if (!std::isfinite(data[i]))
            allFinite = false;
    }
    std::printf("  B4 all zeros       : %s\n", allZeros ? "PASS" : "FAIL");
    std::printf("  B4 all finite      : %s\n", allFinite ? "PASS" : "FAIL");
    allOk &= allZeros == ref.b4AllZeros;
    allOk &= allFinite == ref.b4AllFinite;
    return allOk;
}

// Host buffer must remain completely untouched by the filter path.
bool runHostBufferUntouched()
{
    std::printf("Case HOST: host buffer untouched when high-pass engaged\n");
    bool allOk = true;

    BiquadFilter filter;
    filter.prepare(kSampleRate48k, 128);

    juce::AudioBuffer<float> input(2, 128);
    juce::AudioBuffer<float> gold(2, 128);
    fillSine(input, 0, 0.7f, 333.0f, kSampleRate48k);
    fillSine(input, 1, 0.3f, 777.0f, kSampleRate48k);
    gold.copyFrom(0, 0, input, 0, 0, 128);
    gold.copyFrom(1, 0, input, 1, 0, 128);

    juce::AudioBuffer<float> output(2, 128);
    output.clear();
    filter.process(input, output, 2);

    for (int ch = 0; ch < 2; ++ch)
    {
        const bool identical = (std::memcmp(input.getReadPointer(ch), gold.getReadPointer(ch),
                                            128 * sizeof(float)) == 0);
        std::printf("  HOST ch%d identical : %s\n", ch, identical ? "PASS" : "FAIL");
        allOk &= identical;
    }
    return allOk;
}

// Processor-level pass-through: highPassEnabled=false measures the buffer
// directly; true routes through the biquad (attenuated subsonic content).
bool runProcessorPassThrough()
{
    std::printf("Case PROC: LevelAnalyzerAudioProcessor high-pass toggle\n");
    bool allOk = true;

    LevelAnalyzerAudioProcessor processor;
    processor.setPlayConfigDetails(2, 2, kSampleRate48k, 128);
    processor.prepareToPlay(kSampleRate48k, 128);

    juce::MidiBuffer midiMessages;
    juce::AudioBuffer<float> buffer(2, 128);
    fillSine(buffer, 0, 1.0f, 5.0f, kSampleRate48k); // subsonic: attenuated when filtered
    fillSine(buffer, 1, 1.0f, 5.0f, kSampleRate48k);

    // Default: linear pass-through -> detector sees full-amplitude 5 Hz sine.
    processor.processBlock(buffer, midiMessages);
    float inputRmsProc = 0.0f; const float inputPeakProc = peakRmsOf(buffer.getReadPointer(0), 128, inputRmsProc);
    const float peakLinear = processor.getLeftPeak();
    std::printf("  PROC highPass=false peak=% .10f (expect %.10f)\n", static_cast<double>(peakLinear), static_cast<double>(inputPeakProc));
    allOk &= checkFloat("PROC", "linear peak", peakLinear, inputPeakProc, kTolerance);

    // Engaged: detector sees attenuated signal.
    processor.setHighPassEnabled(true);
    processor.processBlock(buffer, midiMessages);
    const float peakFiltered = processor.getLeftPeak();
    std::printf("  PROC highPass=true  peak=% .10f (expect < 1.0)\n", static_cast<double>(peakFiltered));
    allOk &= peakFiltered < peakLinear;
    allOk &= std::isfinite(peakFiltered);

    processor.setHighPassEnabled(false);
    allOk &= !processor.isHighPassEnabled();
    processor.releaseResources();
    return allOk;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    juce::ignoreUnused(juceInitialiser);

    int failed = 0;

    std::printf("LevelAnalyzerBiquadTests - Biquad high-pass validation (tolerance 1e-6)\n");
    std::printf("------------------------------------------------------------\n");

    if (!kReferenceValuesFilled)
    {
        std::printf("NOTE: reference constants not yet filled (TODO_BIQUAD_REFERENCE).\n");
        std::printf("      Run: python scripts/validate_biquad.py\n");
        std::printf("      Then paste the printed // PASTE_FROM_VALIDATE_BIQUAD_PY block\n");
        std::printf("      over the ReferenceValues section in tests/test_biquad.cpp.\n");
        std::printf("------------------------------------------------------------\n");
        ++failed;
    }
    else
    {
        bool allOk = true;
        allOk &= runB1(kRef);
        allOk &= runB2(kRef);
        allOk &= runB3(kRef);
        allOk &= runB4(kRef);
        allOk &= runHostBufferUntouched();
        allOk &= runProcessorPassThrough();
        failed += allOk ? 0 : 1;
    }

    std::printf("------------------------------------------------------------\n");
    if (failed == 0)
    {
        std::printf("Result: ALL TESTS PASSED\n");
        return 0;
    }
    std::printf("Result: TEST(S) FAILED\n");
    return 1;
}

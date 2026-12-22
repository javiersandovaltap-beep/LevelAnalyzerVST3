// Unit test for LevelAnalyzerAudioProcessor peak/RMS detection.
// Validates getLeftPeak()/getRightPeak()/getLeftRms()/getRightRms() against
// the float32 NumPy reference in scripts/validate_peak_rms.py within 1e-6.
// No external test framework: driven by juce::ScopedJuceInitialiser_GUI and ctest.

#include <cmath>
#include <cstdio>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_events/juce_events.h>

#include "../src/PluginProcessor.h"

namespace
{
constexpr float kSampleRate = 48000.0f;
constexpr float kTolerance = 1e-6f;

struct Case
{
    const char* id;
    int numInputChannels;
    int numSamples;
    float ch0Amplitude;   // sine amplitude on channel 0 (ignored for DC/ramp/empty cases)
    float ch0Frequency;   // sine frequency on channel 0, Hz
    float ch1Amplitude;   // sine amplitude on channel 1 (stereo only)
    float ch1Frequency;   // sine frequency on channel 1, Hz
    bool isDc;            // fill channel 0 with ch0Amplitude as a constant
    bool isRamp;          // fill channel 0 with x[n] = n/(N-1) - 0.5
    float leftPeak;
    float leftRms;
    float rightPeak;
    float rightRms;
};

// Expected values computed with scripts/validate_peak_rms.py (float32).
// NOTE: for stereo input the right readout is measured independently from
// channel 1; for mono input channel 0 is mirrored to the right readout.
// See PeakRmsDetector::process() in src/PeakRmsDetector.cpp.
constexpr Case kCases[] = {
    { "T1", 1, 480,  0.5f, 1000.0f, 0.0f, 0.0f, false, false,  0.5f,             0.35355339f,  0.5f,             0.35355339f }, // sine A=0.5 @ 1000 Hz (10 exact cycles)
    { "T2", 1, 512,  0.0f,   0.0f,  0.0f, 0.0f, false, false,  0.0f,             0.0f,         0.0f,             0.0f         }, // silence
    { "T3", 1, 256, -0.75f,  0.0f,  0.0f, 0.0f,  true, false,  0.75f,            0.75f,        0.75f,            0.75f        }, // DC = -0.75
    { "T4", 2, 1024, 0.8f, 750.0f,  0.25f, 1500.0f, false, false, 0.8f,           0.56568542f,  0.25f,            0.17677670f   }, // stereo asymmetric L 0.8@750 Hz, R 0.25@1500 Hz
    { "T5", 1, 512,  0.6f, 750.0f,  0.0f, 0.0f, false, false,  0.6f,             0.42426407f,  0.6f,             0.42426407f }, // sine A=0.6 @ 750 Hz mirrored to R
    { "T6", 1, 73,   0.0f,   0.0f,  0.0f, 0.0f, false,  true,   0.5f,             0.292657f,    0.5f,             0.292657f    }, // ramp x[n] = n/72 - 0.5 (prime size)
    { "T7", 1, 0,    0.0f,   0.0f,  0.0f, 0.0f, false, false,  0.0f,             0.0f,         0.0f,             0.0f         }, // empty block N=0 after a non-zero block
};

void fillSine(juce::AudioBuffer<float>& buffer, int channel, float amplitude, float frequency)
{
    auto* data = buffer.getWritePointer(channel);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        data[i] = amplitude * std::sin(juce::MathConstants<float>::twoPi * frequency * static_cast<float>(i) / kSampleRate);
}

void fillDc(juce::AudioBuffer<float>& buffer, int channel, float value)
{
    auto* data = buffer.getWritePointer(channel);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        data[i] = value;
}

void fillRamp(juce::AudioBuffer<float>& buffer, int channel)
{
    const int n = buffer.getNumSamples();
    auto* data = buffer.getWritePointer(channel);
    for (int i = 0; i < n; ++i)
        data[i] = static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f;
}

bool checkReadout(const char* caseId, const char* readout, float actual, float expected)
{
    const float diff = std::abs(actual - expected);
    const bool ok = diff < kTolerance;
    std::printf("  %s %-10s actual=% .8f expected=% .8f diff=% .2e  %s\n",
                caseId, readout, actual, expected, static_cast<double>(diff), ok ? "PASS" : "FAIL");
    return ok;
}

void fillBuffer(const Case& c, juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0)
        return;

    if (c.numInputChannels == 2)
    {
        fillSine(buffer, 0, c.ch0Amplitude, c.ch0Frequency);
        fillSine(buffer, 1, c.ch1Amplitude, c.ch1Frequency);
        return;
    }

    if (c.isDc)
    {
        fillDc(buffer, 0, c.ch0Amplitude);
        return;
    }

    if (c.isRamp)
    {
        fillRamp(buffer, 0);
        return;
    }

    fillSine(buffer, 0, c.ch0Amplitude, c.ch0Frequency);
}

bool runCase(const Case& c)
{
    juce::MidiBuffer midiMessages;
    bool allOk = true;

    // Non-zero priming block so T7's empty-block reset is exercised meaningfully.
    const int primeSamples = 128;
    juce::AudioBuffer<float> primeBuffer(c.numInputChannels, primeSamples);
    fillSine(primeBuffer, 0, 0.5f, 440.0f);
    if (c.numInputChannels == 2)
        fillSine(primeBuffer, 1, 0.25f, 880.0f);
    LevelAnalyzerAudioProcessor processor;
    processor.setPlayConfigDetails(c.numInputChannels, c.numInputChannels, kSampleRate, primeSamples);
    processor.prepareToPlay(kSampleRate, primeSamples);
    processor.processBlock(primeBuffer, midiMessages);

    juce::AudioBuffer<float> buffer(c.numInputChannels, c.numSamples);
    fillBuffer(c, buffer);
    processor.processBlock(buffer, midiMessages);

    allOk &= checkReadout(c.id, "leftPeak",  processor.getLeftPeak(),  c.leftPeak);
    allOk &= checkReadout(c.id, "rightPeak", processor.getRightPeak(), c.rightPeak);
    allOk &= checkReadout(c.id, "leftRms",   processor.getLeftRms(),   c.leftRms);
    allOk &= checkReadout(c.id, "rightRms",  processor.getRightRms(),  c.rightRms);

    processor.releaseResources();
    return allOk;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    juce::ignoreUnused(juceInitialiser);

    int failed = 0;
    const int numCases = static_cast<int>(sizeof(kCases) / sizeof(kCases[0]));

    std::printf("LevelAnalyzerTests - Peak/RMS validation (%d cases, tolerance 1e-6)\n", numCases);
    std::printf("------------------------------------------------------------\n");

    for (int i = 0; i < numCases; ++i)
    {
        const auto& c = kCases[i];
        std::printf("Case %s: %d ch, N=%d\n", c.id, c.numInputChannels, c.numSamples);
        if (!runCase(c))
            ++failed;
    }

    std::printf("------------------------------------------------------------\n");
    if (failed == 0)
    {
        std::printf("Result: ALL TESTS PASSED\n");
        return 0;
    }
    std::printf("Result: %d TEST(S) FAILED\n", failed);
    return 1;
}

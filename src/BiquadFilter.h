#pragma once

#include <array>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

// Second-order high-pass biquad conditioning filter placed ahead of
// PeakRmsDetector. Drives two parallel juce::dsp::IIR::Filter<float>
// instances (one per input channel) with shared RBJ Butterworth coefficients
// (kDefaultCutoffHz, kButterworthQ).
//
// Zero heap allocations, locks, or I/O inside process(): safe to call from
// the audio thread. Filter state is allocated/reset exclusively in prepare().
class BiquadFilter
{
public:
    BiquadFilter() = default;
    ~BiquadFilter() = default;

    // Configures both IIR stages with a high-pass at kDefaultCutoffHz /
    // kButterworthQ. Ignores inSampleRate <= 0.0. Allocates a working buffer
    // sized for maxBlockSize samples across 2 channels, then resets state.
    void prepare(double inSampleRate, int maxBlockSize);

    // Clears both IIR stages and the working buffer.
    void reset() noexcept;

    // Filters `input` into `output` for activeInputChannels channels,
    // iterating strictly up to min(input.getNumSamples(), maxAllocatedSamples)
    // using filters[ch].processSample() -- never assumes a fixed block size.
    // `output` must already provide enough samples per channel; no allocation
    // happens here. Channels of `output` beyond the input count are cleared.
    void process(const juce::AudioBuffer<float>& input,
                 juce::AudioBuffer<float>& output,
                 int activeInputChannels) noexcept;

    juce::AudioBuffer<float>& getWorkingBuffer() noexcept { return workingBuffer; }
    int getMaxAllocatedSamples() const noexcept { return maxAllocatedSamples; }

private:
    static constexpr float kDefaultCutoffHz = 20.0f;
    static constexpr float kButterworthQ = 0.70710678f;

    std::array<juce::dsp::IIR::Filter<float>, 2> filters;
    juce::AudioBuffer<float> workingBuffer;
    double sampleRate{ 0.0 };
    int maxAllocatedSamples{ 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BiquadFilter)
};

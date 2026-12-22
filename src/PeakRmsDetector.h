#pragma once

#include <atomic>
#include <cmath>

#include <juce_audio_basics/juce_audio_basics.h>

// Lock-free linear Peak/RMS detector for one audio block.
// Publishes left/right peak and RMS through std::atomic<float> readouts
// that the GUI thread polls via juce::Timer. Zero heap allocations, locks,
// or I/O inside process(): safe to call from the audio thread.
class PeakRmsDetector
{
public:
    PeakRmsDetector() = default;
    ~PeakRmsDetector() = default;

    void prepare(double inSampleRate) noexcept;
    void reset() noexcept;

    // Computes linear Peak and RMS for channel 0, and independently for
    // channel 1 when activeInputChannels > 1; otherwise mirrors channel 0
    // to the right readout. Iterates strictly up to buffer.getNumSamples().
    void process(const juce::AudioBuffer<float>& buffer, int activeInputChannels) noexcept;

    float getLeftPeak() const noexcept { return leftPeak.load(std::memory_order_relaxed); }
    float getRightPeak() const noexcept { return rightPeak.load(std::memory_order_relaxed); }
    float getLeftRms() const noexcept { return leftRms.load(std::memory_order_relaxed); }
    float getRightRms() const noexcept { return rightRms.load(std::memory_order_relaxed); }

private:
    double sampleRate{ 0.0 };

    std::atomic<float> leftPeak{ 0.0f };
    std::atomic<float> rightPeak{ 0.0f };
    std::atomic<float> leftRms{ 0.0f };
    std::atomic<float> rightRms{ 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PeakRmsDetector)
};

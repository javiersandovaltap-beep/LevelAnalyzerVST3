#include "PeakRmsDetector.h"

void PeakRmsDetector::prepare(double inSampleRate) noexcept
{
    sampleRate = inSampleRate;
    reset();
}

void PeakRmsDetector::reset() noexcept
{
    leftPeak.store(0.0f, std::memory_order_relaxed);
    rightPeak.store(0.0f, std::memory_order_relaxed);
    leftRms.store(0.0f, std::memory_order_relaxed);
    rightRms.store(0.0f, std::memory_order_relaxed);
}

void PeakRmsDetector::process(const juce::AudioBuffer<float>& buffer, int activeInputChannels) noexcept
{
    const int numSamples = buffer.getNumSamples();

    // Guard against empty blocks or missing input: report silence and exit
    // before touching any buffer pointer.
    if (numSamples <= 0 || activeInputChannels <= 0)
    {
        reset();
        return;
    }

    // Linear Peak (std::abs) and RMS (sqrt of mean square) for channel 0.
    // Iterate strictly up to buffer.getNumSamples() -- never assume a fixed
    // block size (FL Studio 24 variable buffer). Read-only access: no write
    // pointers, no heap allocations, no locks, no I/O in this callback.
    const float* const leftData = buffer.getReadPointer(0);
    float leftPeakValue = 0.0f;
    float leftRmsSum = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float sample = leftData[i];
        leftPeakValue = juce::jmax(leftPeakValue, std::abs(sample));
        leftRmsSum += sample * sample;
    }

    // Channel 1 if present; otherwise mirror channel 0 to the right readout.
    float rightPeakValue = leftPeakValue;
    float rightRmsSum = leftRmsSum;

    if (activeInputChannels > 1)
    {
        rightPeakValue = 0.0f;
        rightRmsSum = 0.0f;
        const float* const rightData = buffer.getReadPointer(1);

        for (int i = 0; i < numSamples; ++i)
        {
            const float sample = rightData[i];
            rightPeakValue = juce::jmax(rightPeakValue, std::abs(sample));
            rightRmsSum += sample * sample;
        }
    }

    // Publish results with relaxed ordering: GUI polls these atomics via juce::Timer.
    leftPeak.store(leftPeakValue, std::memory_order_relaxed);
    rightPeak.store(rightPeakValue, std::memory_order_relaxed);
    leftRms.store(std::sqrt(leftRmsSum / static_cast<float>(numSamples)), std::memory_order_relaxed);
    rightRms.store(std::sqrt(rightRmsSum / static_cast<float>(numSamples)), std::memory_order_relaxed);
}

#include "BiquadFilter.h"

void BiquadFilter::prepare(double inSampleRate, int maxBlockSize)
{
    // Defensive guard: an invalid sample rate leaves the filter unconfigured
    // (callers must treat prepare() as a no-op in that case).
    if (inSampleRate <= 0.0)
        return;

    sampleRate = inSampleRate;
    maxAllocatedSamples = juce::jmax(maxBlockSize, 4096);

    auto coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass(
        static_cast<float>(sampleRate), kDefaultCutoffHz, kButterworthQ);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = maxBlockSize;
    spec.numChannels = 1;

    for (auto& filter : filters)
    {
        filter.coefficients = coefficients;
        filter.prepare(spec);
    }

    workingBuffer.setSize(2, maxAllocatedSamples, false, true, true);
    reset();
}

void BiquadFilter::reset() noexcept
{
    filters[0].reset();
    filters[1].reset();
    workingBuffer.clear();
}

void BiquadFilter::process(const juce::AudioBuffer<float>& input,
                           juce::AudioBuffer<float>& output,
                           int activeInputChannels) noexcept
{
    const int numSamples = juce::jmin(input.getNumSamples(), maxAllocatedSamples);

    // Defensive guard: empty block or missing input -> silence the output and
    // exit before touching any buffer pointer.
    if (numSamples <= 0 || activeInputChannels <= 0)
    {
        output.clear();
        return;
    }

    const int channelsToProcess = juce::jmin(activeInputChannels, static_cast<int>(filters.size()));
    for (int ch = 0; ch < channelsToProcess; ++ch)
    {
        const float* const inData = input.getReadPointer(ch);
        float* const outData = output.getWritePointer(ch);
        auto& filter = filters[ch];

        for (int i = 0; i < numSamples; ++i)
            outData[i] = filter.processSample(inData[i]);
    }

    // Any output channels without a corresponding input stay silent.
    for (int ch = channelsToProcess; ch < output.getNumChannels(); ++ch)
        output.clear(ch, 0, numSamples);
}

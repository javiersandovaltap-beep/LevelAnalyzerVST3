#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LevelAnalyzerAudioProcessor();
}

LevelAnalyzerAudioProcessor::LevelAnalyzerAudioProcessor()
    : juce::AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
    )
{
}

LevelAnalyzerAudioProcessor::~LevelAnalyzerAudioProcessor() = default;

const juce::String LevelAnalyzerAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool LevelAnalyzerAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool LevelAnalyzerAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool LevelAnalyzerAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double LevelAnalyzerAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int LevelAnalyzerAudioProcessor::getNumPrograms()
{
    return 1;
}

int LevelAnalyzerAudioProcessor::getCurrentProgram()
{
    return 0;
}

void LevelAnalyzerAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String LevelAnalyzerAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void LevelAnalyzerAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void LevelAnalyzerAudioProcessor::prepareToPlay(double inSampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    sampleRate = inSampleRate;

    // Reset all level readouts when the audio thread starts or restarts.
    leftPeak.store(0.0f, std::memory_order_relaxed);
    rightPeak.store(0.0f, std::memory_order_relaxed);
    leftRms.store(0.0f, std::memory_order_relaxed);
    rightRms.store(0.0f, std::memory_order_relaxed);
}

void LevelAnalyzerAudioProcessor::releaseResources()
{
    // Reset all level readouts when the audio thread stops.
    leftPeak.store(0.0f, std::memory_order_relaxed);
    rightPeak.store(0.0f, std::memory_order_relaxed);
    leftRms.store(0.0f, std::memory_order_relaxed);
    rightRms.store(0.0f, std::memory_order_relaxed);
}

bool LevelAnalyzerAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& input = layouts.getMainInputChannelSet();
    const auto& output = layouts.getMainOutputChannelSet();

    // Accept only symmetric mono or stereo input/output layouts.
    return (input == juce::AudioChannelSet::mono() && output == juce::AudioChannelSet::mono())
        || (input == juce::AudioChannelSet::stereo() && output == juce::AudioChannelSet::stereo());
}

float LevelAnalyzerAudioProcessor::getLeftPeak() const noexcept
{
    return leftPeak.load(std::memory_order_relaxed);
}

float LevelAnalyzerAudioProcessor::getRightPeak() const noexcept
{
    return rightPeak.load(std::memory_order_relaxed);
}

float LevelAnalyzerAudioProcessor::getLeftRms() const noexcept
{
    return leftRms.load(std::memory_order_relaxed);
}

float LevelAnalyzerAudioProcessor::getRightRms() const noexcept
{
    return rightRms.load(std::memory_order_relaxed);
}

bool LevelAnalyzerAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* LevelAnalyzerAudioProcessor::createEditor()
{
    return new LevelAnalyzerEditor(*this);
}

void LevelAnalyzerAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ignoreUnused(destData);
}

void LevelAnalyzerAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    juce::ignoreUnused(data, sizeInBytes);
}

const juce::String LevelAnalyzerAudioProcessor::getInputChannelName(int channelIndex) const
{
    return juce::String("Input ") + juce::String(channelIndex + 1);
}

const juce::String LevelAnalyzerAudioProcessor::getOutputChannelName(int channelIndex) const
{
    return juce::String("Output ") + juce::String(channelIndex + 1);
}

bool LevelAnalyzerAudioProcessor::isInputChannelStereoPair(int index) const
{
    juce::ignoreUnused(index);
    return true;
}

bool LevelAnalyzerAudioProcessor::isOutputChannelStereoPair(int index) const
{
    juce::ignoreUnused(index);
    return true;
}

void LevelAnalyzerAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);

    const int numSamples = buffer.getNumSamples();
    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Silence any output channels without a corresponding input channel.
    for (auto channel = totalNumInputChannels; channel < totalNumOutputChannels; ++channel)
        buffer.clear(channel, 0, numSamples);

    // Guard against empty blocks or missing input: report silence and exit
    // before touching any buffer pointer.
    if (numSamples <= 0 || totalNumInputChannels <= 0)
    {
        leftPeak.store(0.0f, std::memory_order_relaxed);
        rightPeak.store(0.0f, std::memory_order_relaxed);
        leftRms.store(0.0f, std::memory_order_relaxed);
        rightRms.store(0.0f, std::memory_order_relaxed);
        return;
    }

    // Linear Peak (std::abs) and RMS (sqrt of mean square) for channel 0.
    // Iterate strictly up to buffer.getNumSamples() â€” never assume a fixed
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

    if (totalNumInputChannels > 1)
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

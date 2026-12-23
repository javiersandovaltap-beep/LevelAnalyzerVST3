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
    ),
    biquadFilter(std::make_unique<BiquadFilter>()),
    peakRmsDetector(std::make_unique<PeakRmsDetector>())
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
    biquadFilter->prepare(inSampleRate, samplesPerBlock);
    peakRmsDetector->prepare(inSampleRate);
}

void LevelAnalyzerAudioProcessor::releaseResources()
{
    biquadFilter->reset();
    peakRmsDetector->reset();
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
    return peakRmsDetector->getLeftPeak();
}

float LevelAnalyzerAudioProcessor::getRightPeak() const noexcept
{
    return peakRmsDetector->getRightPeak();
}

float LevelAnalyzerAudioProcessor::getLeftRms() const noexcept
{
    return peakRmsDetector->getLeftRms();
}

float LevelAnalyzerAudioProcessor::getRightRms() const noexcept
{
    return peakRmsDetector->getRightRms();
}

void LevelAnalyzerAudioProcessor::setHighPassEnabled(bool enabled) noexcept
{
    highPassEnabled.store(enabled, std::memory_order_relaxed);
}

bool LevelAnalyzerAudioProcessor::isHighPassEnabled() const noexcept
{
    return highPassEnabled.load(std::memory_order_relaxed);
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

    const int activeInputChannels = juce::jmin(totalNumInputChannels, buffer.getNumChannels());

    if (highPassEnabled.load(std::memory_order_relaxed) && numSamples > 0 && activeInputChannels > 0)
    {
        // Condition the input through the biquad into a non-allocating stack
        // view over BiquadFilter's working buffer, clamped to the allocated
        // capacity, then measure that view instead of the host buffer. The
        // host buffer remains untouched for pass-through when the toggle is off.
        const int filteredNumSamples = juce::jmin(numSamples, biquadFilter->getMaxAllocatedSamples());
        juce::AudioBuffer<float> filteredView(biquadFilter->getWorkingBuffer().getArrayOfWritePointers(),
                                              activeInputChannels, filteredNumSamples);
        biquadFilter->process(buffer, filteredView, activeInputChannels);
        peakRmsDetector->process(filteredView, activeInputChannels);
    }
    else
    {
        // Linear pass-through: measure the host buffer directly (default path,
        // keeps existing PeakRmsValidation behavior unchanged).
        peakRmsDetector->process(buffer, activeInputChannels);
    }
}

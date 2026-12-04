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

void LevelAnalyzerAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(sampleRate, samplesPerBlock);
}

void LevelAnalyzerAudioProcessor::releaseResources()
{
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

    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Silence any output channels without a corresponding input channel.
    for (auto channel = totalNumInputChannels; channel < totalNumOutputChannels; ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());

    // Pass-through: input already lives in the output buffer. Iterate strictly
    // up to buffer.getNumSamples() — never assume a fixed block size. No heap
    // allocations, no locks, no I/O inside this callback.
    for (auto channel = 0; channel < juce::jmin(totalNumInputChannels, totalNumOutputChannels); ++channel)
    {
        if (channel >= totalNumInputChannels)
            break;

        auto* channelData = buffer.getWritePointer(channel);

        for (auto sample = 0; sample < buffer.getNumSamples(); ++sample)
            channelData[sample] = channelData[sample];
    }
}

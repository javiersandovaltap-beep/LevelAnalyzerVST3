#pragma once

#include <atomic>
#include <cmath>

#include <juce_audio_processors/juce_audio_processors.h>

// Audio processor with real-time linear Peak and RMS detection per block.
// Level readouts are exposed through lock-free atomics for the GUI thread.
class LevelAnalyzerAudioProcessor : public juce::AudioProcessor
{
public:
    LevelAnalyzerAudioProcessor();
    ~LevelAnalyzerAudioProcessor() override;

    void prepareToPlay(double inSampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    const juce::String getInputChannelName(int channelIndex) const override;
    const juce::String getOutputChannelName(int channelIndex) const override;
    bool isInputChannelStereoPair(int index) const override;
    bool isOutputChannelStereoPair(int index) const override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    // Lock-free level readouts for the GUI thread (polled via juce::Timer).
    float getLeftPeak() const noexcept;
    float getRightPeak() const noexcept;
    float getLeftRms() const noexcept;
    float getRightRms() const noexcept;

private:
    double sampleRate = 0.0;

    std::atomic<float> leftPeak{ 0.0f };
    std::atomic<float> rightPeak{ 0.0f };
    std::atomic<float> leftRms{ 0.0f };
    std::atomic<float> rightRms{ 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LevelAnalyzerAudioProcessor)
};

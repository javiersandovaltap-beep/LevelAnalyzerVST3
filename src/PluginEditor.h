#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// Editor skeleton: fixed 400x300 window showing the plugin name/version.
class LevelAnalyzerEditor : public juce::AudioProcessorEditor
{
public:
    LevelAnalyzerEditor(LevelAnalyzerAudioProcessor& processor);
    ~LevelAnalyzerEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    LevelAnalyzerAudioProcessor& audioProcessor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LevelAnalyzerEditor)
};

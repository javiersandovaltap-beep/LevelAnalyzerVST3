#include "PluginEditor.h"

LevelAnalyzerEditor::LevelAnalyzerEditor(LevelAnalyzerAudioProcessor& processor)
    : AudioProcessorEditor(&processor)
    , audioProcessor(processor)
{
    juce::ignoreUnused(audioProcessor);
    setSize(400, 300);
}

LevelAnalyzerEditor::~LevelAnalyzerEditor() = default;

void LevelAnalyzerEditor::paint(juce::Graphics& g)
{
    juce::ignoreUnused(g);
    g.fillAll(juce::Colours::black);

    g.setColour(juce::Colours::white);
    g.setFont(24.0f);
    g.drawFittedText("LevelAnalyzer v0.1",
                     getLocalBounds(),
                     juce::Justification::centred,
                     1);
}

void LevelAnalyzerEditor::resized()
{
}

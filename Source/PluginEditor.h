#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Lyrics.h"

class SimplesvsAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SimplesvsAudioProcessorEditor(SimplesvsAudioProcessor&);
    ~SimplesvsAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    class StageWindow;
    void timerCallback() override;
    void loadLyrics();
    void updateLyrics();
    SimplesvsAudioProcessor& processor;
    juce::TextButton importButton { "Abrir LRC/TXT" }, stageButton { "Abrir palco" };
    juce::TextButton downButton { "−" }, upButton { "+" };
    juce::Label title, current, next, keyLabel;
    std::vector<LyricLine> lines;
    int transposeSemitones = 0;
    std::unique_ptr<StageWindow> stage;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimplesvsAudioProcessorEditor)
};

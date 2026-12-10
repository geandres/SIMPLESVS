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
    void saveSettings();
    SimplesvsAudioProcessor& processor;
    juce::TextButton importButton { "Abrir LRC/TXT" }, stageButton { "Abrir palco" };
    juce::TextButton downButton { "−" }, upButton { "+" };
    juce::TextButton earlierButton { "−0,2 s" }, laterButton { "+0,2 s" };
    juce::Slider fontSlider, capoSlider, offsetSlider;
    juce::ComboBox alignmentBox, themeBox;
    juce::Label title, current, next, keyLabel, fontLabel, capoLabel, offsetLabel;
    std::vector<LyricLine> lines;
    int transposeSemitones = 0;
    int capo = 0;
    double timeOffset = 0.0;
    juce::String sourceLyrics;
    float stageFontSize = 52.0f;
    int alignment = 1;
    int stageTheme = 0;
    std::unique_ptr<StageWindow> stage;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimplesvsAudioProcessorEditor)
};

#pragma once
#include <JuceHeader.h>
#include "Lyrics.h"

class SimplesvsAudioProcessor;

class SimplesvsStageWindow final : public juce::DocumentWindow, private juce::Timer
{
public:
    explicit SimplesvsStageWindow(SimplesvsAudioProcessor&);
    void show();
    void closeButtonPressed() override;

private:
    class View;
    void timerCallback() override;
    void refreshStyle();
    SimplesvsAudioProcessor& processor;
    juce::String sourceLyrics;
    View* view = nullptr;
    std::vector<LyricLine> lines;
    int transposeSemitones = 0;
    int capo = 0;
    int alignment = 0;
    int theme = 0;
    double timeOffset = 0.0;
    float fontSize = 52.0f;
};

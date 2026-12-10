#pragma once
#include <JuceHeader.h>
#include <vector>

struct LyricLine
{
    double timeSeconds = 0.0;
    juce::String text;
};

class Lyrics
{
public:
    static std::vector<LyricLine> parse(const juce::String& contents);
    static juce::String transpose(const juce::String& text, int semitones);
    static int currentLine(const std::vector<LyricLine>& lines, double seconds);
};

#include "StageWindow.h"
#include "PluginProcessor.h"
#include "Lyrics.h"

class SimplesvsStageWindow::View final : public juce::Component
{
public:
    View()
    {
        addAndMakeVisible(current);
        addAndMakeVisible(next);
        addAndMakeVisible(capoLabel);
        current.setJustificationType(juce::Justification::centred);
        current.setColour(juce::Label::textColourId, juce::Colours::white);
        next.setJustificationType(juce::Justification::centred);
        next.setColour(juce::Label::textColourId, juce::Colour(0xff9ca8ba));
        capoLabel.setJustificationType(juce::Justification::centred);
        capoLabel.setColour(juce::Label::textColourId, juce::Colour(0xff9ca8ba));
    }

    void setLines(const juce::String& now, const juce::String& after, int capo)
    {
        current.setText(now, juce::dontSendNotification);
        next.setText(after, juce::dontSendNotification);
        capoLabel.setText(capo > 0 ? "Capo " + juce::String(capo) : "", juce::dontSendNotification);
    }

    void setStyle(float fontSize, int alignment, int theme)
    {
        const auto justification = alignment == 1 ? juce::Justification::centredLeft :
                                   alignment == 2 ? juce::Justification::centredRight :
                                                    juce::Justification::centred;
        current.setJustificationType(justification);
        next.setJustificationType(justification);
        capoLabel.setJustificationType(justification);
        current.setFont(juce::Font(fontSize, juce::Font::bold));
        next.setFont(juce::Font(fontSize * 0.58f));
        capoLabel.setFont(juce::Font(fontSize * 0.34f));
        const juce::Colour backgrounds[] = { juce::Colour(0xff10131a), juce::Colour(0xfff4f1e8),
                                              juce::Colour(0xff0b3028) };
        const juce::Colour foregrounds[] = { juce::Colours::white, juce::Colour(0xff202020),
                                              juce::Colour(0xffe6fff4) };
        const auto index = juce::jlimit(0, 2, theme);
        background = backgrounds[index];
        current.setColour(juce::Label::textColourId, foregrounds[index]);
        next.setColour(juce::Label::textColourId, foregrounds[index].withAlpha(0.68f));
        capoLabel.setColour(juce::Label::textColourId, foregrounds[index].withAlpha(0.68f));
        repaint();
    }

    void paint(juce::Graphics& g) override { g.fillAll(background); }
    void resized() override
    {
        auto area = getLocalBounds().reduced(34);
        capoLabel.setBounds(area.removeFromTop(38));
        current.setBounds(area.removeFromTop(getHeight() * 2 / 3));
        next.setBounds(area);
    }

private:
    juce::Label current, next, capoLabel;
    juce::Colour background { 0xff10131a };
};

SimplesvsStageWindow::SimplesvsStageWindow(SimplesvsAudioProcessor& owner)
    : DocumentWindow("SIMPLESVS | Palco", juce::Colour(0xff10131a), DocumentWindow::closeButton),
      processor(owner)
{
    view = new View();
    setContentOwned(view, true);
    setResizable(true, true);
    centreWithSize(1100, 600);
    const auto saved = processor.getSavedState();
    sourceLyrics = saved.getProperty("lyrics", juce::var()).toString();
    lines = Lyrics::parse(sourceLyrics);
    refreshStyle();
    startTimerHz(30);
}

void SimplesvsStageWindow::show()
{
    setVisible(true);
    toFront(true);
}

void SimplesvsStageWindow::closeButtonPressed()
{
    setVisible(false);
}

void SimplesvsStageWindow::refreshStyle()
{
    if (view != nullptr)
        view->setStyle(fontSize, alignment, theme);
}

void SimplesvsStageWindow::timerCallback()
{
    const auto saved = processor.getSavedState();
    const auto updatedLyrics = saved.getProperty("lyrics", juce::var()).toString();
    if (updatedLyrics != sourceLyrics)
    {
        sourceLyrics = updatedLyrics;
        lines = Lyrics::parse(sourceLyrics);
    }

    const auto nextFont = (float) saved.getProperty("fontSize", 52.0);
    const auto nextAlignment = (int) saved.getProperty("alignment", 1);
    const auto nextTheme = (int) saved.getProperty("theme", 0);
    if (nextFont != fontSize || nextAlignment != alignment || nextTheme != theme)
    {
        fontSize = nextFont;
        alignment = nextAlignment;
        theme = nextTheme;
        refreshStyle();
    }

    transposeSemitones = (int) saved.getProperty("transpose", 0);
    capo = (int) saved.getProperty("capo", 0);
    timeOffset = (double) saved.getProperty("offset", 0.0);
    const auto index = Lyrics::currentLine(lines, processor.getHostTimeSeconds() + timeOffset);
    const auto now = index >= 0 ? Lyrics::transpose(lines[(size_t) index].text, transposeSemitones)
                                : juce::String{};
    const auto after = index >= 0 && (size_t)(index + 1) < lines.size()
                         ? Lyrics::transpose(lines[(size_t)(index + 1)].text, transposeSemitones)
                         : juce::String{};
    if (view != nullptr)
        view->setLines(now, after, capo);
}

#include "PluginEditor.h"
#include <array>

namespace
{
class StageView final : public juce::Component
{
public:
    StageView()
    {
        addAndMakeVisible(current);
        addAndMakeVisible(next);
        current.setJustificationType(juce::Justification::centred);
        current.setFont(juce::Font(48.0f, juce::Font::bold));
        current.setColour(juce::Label::textColourId, juce::Colours::white);
        next.setJustificationType(juce::Justification::centred);
        next.setFont(juce::Font(30.0f));
        next.setColour(juce::Label::textColourId, juce::Colour(0xff9ca8ba));
        addAndMakeVisible(capo);
        capo.setJustificationType(juce::Justification::centred);
        capo.setFont(juce::Font(18.0f));
        capo.setColour(juce::Label::textColourId, juce::Colour(0xff9ca8ba));
    }
    void setLines(const juce::String& now, const juce::String& after, int capoPosition)
    {
        current.setText(now, juce::dontSendNotification);
        next.setText(after, juce::dontSendNotification);
        capo.setText(capoPosition > 0 ? "Capo " + juce::String(capoPosition) : "", juce::dontSendNotification);
    }
    void setStyle(float fontSize, int alignment, int theme)
    {
        const auto justification = alignment == 0 ? juce::Justification::centredLeft :
                                   alignment == 2 ? juce::Justification::centredRight :
                                                    juce::Justification::centred;
        current.setJustificationType(justification);
        next.setJustificationType(justification);
        capo.setJustificationType(justification);
        current.setFont(juce::Font(fontSize, juce::Font::bold));
        next.setFont(juce::Font(fontSize * 0.58f));
        const juce::Colour background[] = { juce::Colour(0xff10131a), juce::Colour(0xfff4f1e8),
                                            juce::Colour(0xff0b3028) };
        const juce::Colour foreground[] = { juce::Colours::white, juce::Colour(0xff202020),
                                            juce::Colour(0xffe6fff4) };
        const auto index = juce::jlimit(0, 2, theme);
        backgroundColour = background[index];
        current.setColour(juce::Label::textColourId, foreground[index]);
        next.setColour(juce::Label::textColourId, foreground[index].withAlpha(0.68f));
        capo.setColour(juce::Label::textColourId, foreground[index].withAlpha(0.68f));
        repaint();
    }
    void paint(juce::Graphics& g) override { g.fillAll(backgroundColour); }
    void resized() override
    {
        auto area = getLocalBounds().reduced(30);
        current.setBounds(area.removeFromTop(getHeight() * 2 / 3));
        next.setBounds(area);
        capo.setBounds(10, 8, getWidth() - 20, 30);
    }
private:
    juce::Label current, next, capo;
    juce::Colour backgroundColour { 0xff10131a };
};
}

class SimplesvsAudioProcessorEditor::StageWindow final : public juce::DocumentWindow
{
public:
    StageWindow() : DocumentWindow("SIMPLESVS | Palco", juce::Colour(0xff10131a),
                                   DocumentWindow::closeButton)
    {
        setContentOwned(new StageView(), true);
        setResizable(true, true);
        centreWithSize(1100, 600);
    }
    void closeButtonPressed() override { setVisible(false); }
    void showLines(const juce::String& now, const juce::String& after, int capoPosition)
    {
        if (auto* view = dynamic_cast<StageView*>(getContentComponent()))
            view->setLines(now, after, capoPosition);
    }
    void setStyle(float fontSize, int alignment, int theme)
    {
        if (auto* view = dynamic_cast<StageView*>(getContentComponent()))
            view->setStyle(fontSize, alignment, theme);
    }
};

SimplesvsAudioProcessorEditor::SimplesvsAudioProcessorEditor(SimplesvsAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(1120, 680);
    title.setText("SIMPLESVS", juce::dontSendNotification);
    title.setFont(juce::Font(28.0f, juce::Font::bold));
    title.setColour(juce::Label::textColourId, juce::Colour(0xfff2f4f8));
    addAndMakeVisible(title);
    const std::array<juce::Component*, 17> controls {
        &importButton, &stageButton, &downButton, &upButton, &earlierButton, &laterButton,
        &fontSlider, &capoSlider, &offsetSlider, &alignmentBox, &themeBox, &current, &next,
        &keyLabel, &fontLabel, &capoLabel, &offsetLabel
    };
    for (auto* component : controls)
        addAndMakeVisible(component);
    current.setJustificationType(juce::Justification::centred);
    current.setFont(juce::Font(32.0f, juce::Font::bold));
    current.setColour(juce::Label::textColourId, juce::Colours::white);
    next.setJustificationType(juce::Justification::centred);
    next.setFont(juce::Font(22.0f));
    next.setColour(juce::Label::textColourId, juce::Colour(0xff9ca8ba));
    keyLabel.setJustificationType(juce::Justification::centred);
    fontLabel.setText("Fonte do palco", juce::dontSendNotification);
    capoLabel.setText("Capo", juce::dontSendNotification);
    offsetLabel.setText("Ajuste fino (s)", juce::dontSendNotification);
    fontSlider.setRange(28.0, 110.0, 1.0);
    fontSlider.setValue(52.0, juce::dontSendNotification);
    capoSlider.setRange(0.0, 12.0, 1.0);
    capoSlider.setValue(0.0, juce::dontSendNotification);
    offsetSlider.setRange(-10.0, 10.0, 0.2);
    offsetSlider.setValue(0.0, juce::dontSendNotification);
    offsetSlider.setTextValueSuffix(" s");
    alignmentBox.addItem("Esquerda", 1); alignmentBox.addItem("Centro", 2); alignmentBox.addItem("Direita", 3);
    themeBox.addItem("Escuro", 1); themeBox.addItem("Claro", 2); themeBox.addItem("Verde", 3);
    const auto saved = processor.getSavedState();
    sourceLyrics = saved.getProperty("lyrics", {}).toString();
    lines = Lyrics::parse(sourceLyrics);
    transposeSemitones = (int) saved.getProperty("transpose", 0);
    capo = (int) saved.getProperty("capo", 0);
    timeOffset = (double) saved.getProperty("offset", 0.0);
    stageFontSize = (float) saved.getProperty("fontSize", 52.0);
    alignment = (int) saved.getProperty("alignment", 1);
    stageTheme = (int) saved.getProperty("theme", 0);
    fontSlider.setValue(stageFontSize, juce::dontSendNotification);
    capoSlider.setValue(capo, juce::dontSendNotification);
    offsetSlider.setValue(timeOffset, juce::dontSendNotification);
    alignmentBox.setSelectedId(alignment + 1, juce::dontSendNotification);
    themeBox.setSelectedId(stageTheme + 1, juce::dontSendNotification);
    importButton.onClick = [this] { loadLyrics(); };
    stageButton.onClick = [this]
    {
        if (!stage) stage = std::make_unique<StageWindow>();
        stage->setStyle(stageFontSize, alignment, stageTheme);
        stage->setVisible(true);
        stage->toFront(true);
    };
    downButton.onClick = [this] { transposeSemitones = (transposeSemitones + 11) % 12; saveSettings(); updateLyrics(); };
    upButton.onClick = [this] { transposeSemitones = (transposeSemitones + 1) % 12; saveSettings(); updateLyrics(); };
    earlierButton.onClick = [this] { offsetSlider.setValue(timeOffset - 0.2); };
    laterButton.onClick = [this] { offsetSlider.setValue(timeOffset + 0.2); };
    fontSlider.onValueChange = [this] { stageFontSize = (float) fontSlider.getValue(); saveSettings(); if (stage) stage->setStyle(stageFontSize, alignment, stageTheme); };
    capoSlider.onValueChange = [this] { capo = (int) capoSlider.getValue(); saveSettings(); updateLyrics(); };
    offsetSlider.onValueChange = [this] { timeOffset = offsetSlider.getValue(); saveSettings(); updateLyrics(); };
    alignmentBox.onChange = [this] { alignment = alignmentBox.getSelectedId() - 1; saveSettings(); if (stage) stage->setStyle(stageFontSize, alignment, stageTheme); };
    themeBox.onChange = [this] { stageTheme = themeBox.getSelectedId() - 1; saveSettings(); if (stage) stage->setStyle(stageFontSize, alignment, stageTheme); };
    startTimerHz(20);
}

SimplesvsAudioProcessorEditor::~SimplesvsAudioProcessorEditor() { stopTimer(); }

void SimplesvsAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171b24));
    g.setColour(juce::Colour(0xff252c38));
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(18), 16.0f);
}

void SimplesvsAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(30);
    title.setBounds(area.removeFromTop(48));
    auto row = area.removeFromTop(42);
    importButton.setBounds(row.removeFromLeft(145)); row.removeFromLeft(8);
    stageButton.setBounds(row.removeFromLeft(130)); row.removeFromLeft(18);
    downButton.setBounds(row.removeFromLeft(40)); upButton.setBounds(row.removeFromLeft(40));
    row.removeFromLeft(8); keyLabel.setBounds(row.removeFromLeft(120));
    earlierButton.setBounds(row.removeFromLeft(70)); laterButton.setBounds(row.removeFromLeft(70));
    row = area.removeFromTop(58);
    fontLabel.setBounds(row.removeFromLeft(100)); fontSlider.setBounds(row.removeFromLeft(185)); row.removeFromLeft(12);
    capoLabel.setBounds(row.removeFromLeft(45)); capoSlider.setBounds(row.removeFromLeft(100)); row.removeFromLeft(12);
    offsetLabel.setBounds(row.removeFromLeft(120)); offsetSlider.setBounds(row.removeFromLeft(180));
    row = area.removeFromTop(40);
    alignmentBox.setBounds(row.removeFromLeft(150)); row.removeFromLeft(8); themeBox.setBounds(row.removeFromLeft(120));
    area.removeFromTop(16);
    current.setBounds(area.removeFromTop(220));
    next.setBounds(area.removeFromTop(110));
}

void SimplesvsAudioProcessorEditor::loadLyrics()
{
    auto chooser = std::make_shared<juce::FileChooser>("Escolha letras sincronizadas", juce::File{},
                                                       "*.lrc;*.txt");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file.existsAsFile())
            {
                sourceLyrics = file.loadFileAsString();
                lines = Lyrics::parse(sourceLyrics);
                processor.setSavedValue("lyrics", sourceLyrics);
                updateLyrics();
            }
        });
}

void SimplesvsAudioProcessorEditor::timerCallback() { updateLyrics(); }

void SimplesvsAudioProcessorEditor::updateLyrics()
{
    double seconds = 0.0;
    if (auto* playhead = processor.getPlayHead())
        if (auto pos = playhead->getPosition())
            seconds = pos->getTimeInSeconds().orFallback(0.0) + timeOffset;

    const auto index = Lyrics::currentLine(lines, seconds);
    const auto now = index >= 0 ? Lyrics::transpose(lines[(size_t) index].text, transposeSemitones)
                                : juce::String("Carregue um arquivo LRC ou TXT");
    const auto after = index + 1 >= 0 && (size_t) (index + 1) < lines.size()
                         ? Lyrics::transpose(lines[(size_t) (index + 1)].text, transposeSemitones)
                         : juce::String{};
    current.setText(now, juce::dontSendNotification);
    next.setText(after, juce::dontSendNotification);
    const auto displayShift = transposeSemitones >= 7 ? transposeSemitones - 12 : transposeSemitones;
    keyLabel.setText("Tom: " + juce::String(displayShift) + " semitons", juce::dontSendNotification);
    capoLabel.setText("Capo " + juce::String(capo), juce::dontSendNotification);
    if (stage) stage->showLines(now, after, capo);
}

void SimplesvsAudioProcessorEditor::saveSettings()
{
    processor.setSavedValue("lyrics", sourceLyrics);
    processor.setSavedValue("transpose", transposeSemitones);
    processor.setSavedValue("capo", capo);
    processor.setSavedValue("offset", timeOffset);
    processor.setSavedValue("fontSize", stageFontSize);
    processor.setSavedValue("alignment", alignment);
    processor.setSavedValue("theme", stageTheme);
}

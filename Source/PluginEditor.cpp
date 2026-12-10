#include "PluginEditor.h"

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
    }
    void setLines(const juce::String& now, const juce::String& after)
    {
        current.setText(now, juce::dontSendNotification);
        next.setText(after, juce::dontSendNotification);
    }
    void resized() override
    {
        auto area = getLocalBounds().reduced(30);
        current.setBounds(area.removeFromTop(getHeight() * 2 / 3));
        next.setBounds(area);
    }
private:
    juce::Label current, next;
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
    void showLines(const juce::String& now, const juce::String& after)
    {
        if (auto* view = dynamic_cast<StageView*>(getContentComponent()))
            view->setLines(now, after);
    }
};

SimplesvsAudioProcessorEditor::SimplesvsAudioProcessorEditor(SimplesvsAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(900, 560);
    title.setText("SIMPLESVS", juce::dontSendNotification);
    title.setFont(juce::Font(28.0f, juce::Font::bold));
    title.setColour(juce::Label::textColourId, juce::Colour(0xfff2f4f8));
    addAndMakeVisible(title);
    const std::array<juce::Component*, 7> controls {
        &importButton, &stageButton, &downButton, &upButton, &current, &next, &keyLabel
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
    importButton.onClick = [this] { loadLyrics(); };
    stageButton.onClick = [this]
    {
        if (!stage) stage = std::make_unique<StageWindow>();
        stage->setVisible(true);
        stage->toFront(true);
    };
    downButton.onClick = [this] { transposeSemitones = (transposeSemitones + 11) % 12; updateLyrics(); };
    upButton.onClick = [this] { transposeSemitones = (transposeSemitones + 1) % 12; updateLyrics(); };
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
    auto area = getLocalBounds().reduced(36);
    title.setBounds(area.removeFromTop(52));
    auto controls = area.removeFromTop(48);
    importButton.setBounds(controls.removeFromLeft(150));
    controls.removeFromLeft(12);
    stageButton.setBounds(controls.removeFromLeft(130));
    controls.removeFromLeft(24);
    downButton.setBounds(controls.removeFromLeft(42));
    upButton.setBounds(controls.removeFromLeft(42));
    keyLabel.setBounds(controls.removeFromLeft(110));
    area.removeFromTop(40);
    current.setBounds(area.removeFromTop(180));
    next.setBounds(area.removeFromTop(100));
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
                lines = Lyrics::parse(file.loadFileAsString());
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
            seconds = pos->getTimeInSeconds().orFallback(0.0);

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
    if (stage) stage->showLines(now, after);
}

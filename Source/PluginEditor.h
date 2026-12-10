#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Lyrics.h"

class SyncEditor : public juce::TextEditor
{
public:
    std::function<void()> onSpace;
    std::function<void(double)> onNudge;
    bool keyPressed(const juce::KeyPress&) override;
};

class SimplesvsAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SimplesvsAudioProcessorEditor(SimplesvsAudioProcessor&);
    ~SimplesvsAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
private:
    void timerCallback() override;
    void loadLyrics();
    void updateLyrics();
    void saveSettings();
    void markCurrentLine();
    void adjustTime(double);
    void resumeSelected();
    void saveProject();
    void openProject();
    void exportLyrics();
    SimplesvsAudioProcessor& processor;
    juce::TextButton importButton { "Importar LRC / TXT" }, stageButton { "Abrir palco" }, playButton { "Play" };
    juce::TextButton saveButton { "Salvar projeto" }, resumeButton { "Retomar selecionado" }, lyricsTrackButton { "Mostrar pista lyrics" };
    juce::TextButton transcribeButton { "Transcrever com IA" }, adjustButton { "Ajustar tons" }, exportButton { "Exportar LRC/TXT" };
    juce::TextButton setlistButton { "Show / Setlist" }, stemsButton { "Separar áudio IA" }, openButton { "Abrir projeto" };
    juce::TextButton earlierButton { "F11  −0,2 s" }, laterButton { "F12  +0,2 s" };
    std::array<juce::TextButton,8> tabs;
    juce::TextButton downButton { "−" }, upButton { "+" };
    juce::Slider fontSlider, capoSlider, offsetSlider;
    juce::ComboBox alignmentBox, themeBox;
    SyncEditor editor;
    juce::Label title, current, next, keyLabel, fontLabel, capoLabel, offsetLabel, status, hint;
    juce::ComboBox blocksBefore;
    std::vector<LyricLine> lines;
    int transposeSemitones = 0;
    int capo = 0;
    double timeOffset = 0.0;
    juce::String sourceLyrics;
    float stageFontSize = 52.0f;
    int alignment = 1;
    int stageTheme = 0;
    int page = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimplesvsAudioProcessorEditor)
};

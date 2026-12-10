#pragma once
#include <JuceHeader.h>

class SimplesvsStageWindow;

class SimplesvsAudioProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    SimplesvsAudioProcessor();
    ~SimplesvsAudioProcessor() override;
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SIMPLESVS"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::ValueTree getSavedState() const;
    void replaceSavedState(const juce::ValueTree&);
    void setSavedValue(const juce::String& key, const juce::var& value);
    juce::var getSavedValue(const juce::String& key, const juce::var& fallback = {}) const;
    double getHostTimeSeconds() const noexcept { return hostTimeSeconds.load(); }
    bool isHostPlaying() const noexcept { return hostPlaying.load(); }
    void showStageWindow();
    void requestTransportToggle();
    void requestSeekAndPlay(double seconds);
    void requestShowLyricsTrack(const juce::String& lrcText);
    void requestTrackTranspose(int semitones);
    void requestTranscription();
    void requestStemSeparation(const juce::String& mode);
    void requestSetlistWindow();
private:
    void timerCallback() override;
    void sendReaperCommand(const juce::String& command, const juce::String& argument = {});
    mutable juce::CriticalSection savedStateLock;
    juce::ValueTree savedState { "SIMPLESVS" };
    std::atomic<double> hostTimeSeconds { 0.0 };
    std::atomic<bool> hostPlaying { false };
    std::atomic<bool> stageOpenRequested { false };
    std::unique_ptr<SimplesvsStageWindow> stageWindow;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimplesvsAudioProcessor)
};

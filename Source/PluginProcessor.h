#pragma once
#include <JuceHeader.h>

class SimplesvsAudioProcessor final : public juce::AudioProcessor
{
public:
    SimplesvsAudioProcessor();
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
    double get tailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::ValueTree getSavedState() const;
    void setSavedValue(const juce::String& key, const juce::var& value);
    juce::var getSavedValue(const juce::String& key, const juce::var& fallback = {}) const;
private:
    mutable juce::CriticalSection savedStateLock;
    juce::ValueTree savedState { "SIMPLESVS" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimplesvsAudioProcessor)
};

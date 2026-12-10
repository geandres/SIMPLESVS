#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "StageWindow.h"

SimplesvsAudioProcessor::SimplesvsAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Entrada", juce::AudioChannelSet::stereo(), true)
                                       .withOutput("Saída", juce::AudioChannelSet::stereo(), true))
{
}

SimplesvsAudioProcessor::~SimplesvsAudioProcessor()
{
    cancelPendingUpdate();
    stageWindow.reset();
}

bool SimplesvsAudioProcessor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    const auto out = layout.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void SimplesvsAudioProcessor::processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer& midi)
{
    midi.clear();
    if (auto* playhead = getPlayHead())
    {
        if (auto position = playhead->getPosition())
        {
            hostTimeSeconds.store(position->getTimeInSeconds().orFallback(0.0));
            const auto playingNow = position->getIsPlaying();
            const auto wasPlaying = hostPlaying.exchange(playingNow);
            if (playingNow && !wasPlaying)
                triggerAsyncUpdate();
        }
    }
}

juce::AudioProcessorEditor* SimplesvsAudioProcessor::createEditor()
{
    return new SimplesvsAudioProcessorEditor(*this);
}

juce::ValueTree SimplesvsAudioProcessor::getSavedState() const
{
    const juce::ScopedLock lock(savedStateLock);
    return savedState.createCopy();
}

void SimplesvsAudioProcessor::replaceSavedState(const juce::ValueTree& state)
{
    if (!state.hasType(juce::Identifier("SIMPLESVS"))) return;
    const juce::ScopedLock lock(savedStateLock);
    savedState = state.createCopy();
}

void SimplesvsAudioProcessor::setSavedValue(const juce::String& key, const juce::var& value)
{
    const juce::ScopedLock lock(savedStateLock);
    savedState.setProperty(juce::Identifier(key), value, nullptr);
}

juce::var SimplesvsAudioProcessor::getSavedValue(const juce::String& key, const juce::var& fallback) const
{
    const juce::ScopedLock lock(savedStateLock);
    return savedState.getProperty(juce::Identifier(key), fallback);
}

void SimplesvsAudioProcessor::handleAsyncUpdate()
{
    if (!isHostPlaying())
        return;
    if (!stageWindow)
        stageWindow = std::make_unique<SimplesvsStageWindow>(*this);
    stageWindow->show();
}

void SimplesvsAudioProcessor::showStageWindow()
{
    if (!stageWindow)
        stageWindow = std::make_unique<SimplesvsStageWindow>(*this);
    stageWindow->show();
}

void SimplesvsAudioProcessor::requestTransportToggle()
{
    if (auto* playhead = getPlayHead(); playhead != nullptr && playhead->canControlTransport())
    {
        playhead->transportPlay(!isHostPlaying());
        return;
    }
    sendReaperCommand(isHostPlaying() ? "STOP" : "PLAY");
}

void SimplesvsAudioProcessor::sendReaperCommand(const juce::String& command, const juce::String& argument)
{
    const auto appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    const auto bridgeFolder = appData.getChildFile("SIMPLESVS");
    if (bridgeFolder.createDirectory().wasOk())
    {
        const auto line = command + "|" + juce::String(juce::Time::currentTimeMillis()) + "|" + argument;
        bridgeFolder.getChildFile("transport.txt").replaceWithText(line);
    }
}

void SimplesvsAudioProcessor::requestSeekAndPlay(double seconds)
{
    sendReaperCommand("SEEK", juce::String(juce::jmax(0.0, seconds), 3));
}

void SimplesvsAudioProcessor::requestShowLyricsTrack(const juce::String& lrcText)
{
    const auto folder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                            .getChildFile("SIMPLESVS");
    if (folder.createDirectory().wasOk())
    {
        folder.getChildFile("lyrics.lrc").replaceWithText(lrcText);
        sendReaperCommand("LYRICS");
    }
}

void SimplesvsAudioProcessor::requestTrackTranspose(int semitones)
{
    if (semitones != 0)
        sendReaperCommand("TRANSPOSE", juce::String(semitones));
}

void SimplesvsAudioProcessor::requestTranscription()
{
    sendReaperCommand("TRANSCRIBE");
}

void SimplesvsAudioProcessor::requestStemSeparation(const juce::String& mode)
{
    sendReaperCommand("STEMS", mode);
}

void SimplesvsAudioProcessor::requestSetlistWindow()
{
    sendReaperCommand("SETLIST");
}

void SimplesvsAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    const juce::ScopedLock lock(savedStateLock);
    if (auto xml = savedState.createXml())
        copyXmlToBinary(*xml, destination);
}

void SimplesvsAudioProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
    {
        auto restored = juce::ValueTree::fromXml(*xml);
        if (restored.hasType(juce::Identifier("SIMPLESVS")))
        {
            const juce::ScopedLock lock(savedStateLock);
            savedState = std::move(restored);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimplesvsAudioProcessor();
}

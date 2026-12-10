#include "PluginProcessor.h"
#include "PluginEditor.h"

SimplesvsAudioProcessor::SimplesvsAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Entrada", juce::AudioChannelSet::stereo(), true)
                                       .withOutput("Saída", juce::AudioChannelSet::stereo(), true))
{
}

bool SimplesvsAudioProcessor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    const auto out = layout.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void SimplesvsAudioProcessor::processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer& midi)
{
    midi.clear();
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

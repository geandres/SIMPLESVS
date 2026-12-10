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

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimplesvsAudioProcessor();
}

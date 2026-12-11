#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "MixData.h"

GainZeroProcessor::GainZeroProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GAINZERO", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout GainZeroProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "kick", 1 },
        "Kick (pico alvo dBFS)",
        juce::NormalisableRange<float> (gz::kickMin, gz::kickMax, 0.5f),
        gz::kickDefault));

    // Elemento que esta instância mede (cada canal escolhe o seu)
    juce::StringArray names;
    for (int i = 0; i < gz::numElements; ++i)
        names.add (juce::String (juce::CharPointer_UTF8 (gz::elements[i].name)));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sel", 1 }, "Elemento medido", names, 0));

    return layout;
}

bool GainZeroProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == out;
}

void GainZeroProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Só mede o pico. Não altera o áudio.
    const int n = buffer.getNumSamples();
    float m = 0.0f;

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        m = juce::jmax (m, buffer.getMagnitude (ch, 0, n));

    float cur = peakLinear.load (std::memory_order_relaxed);
    while (m > cur && ! peakLinear.compare_exchange_weak (cur, m, std::memory_order_relaxed)) {}
}

juce::AudioProcessorEditor* GainZeroProcessor::createEditor()
{
    return new GainZeroEditor (*this);
}

void GainZeroProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void GainZeroProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GainZeroProcessor();
}

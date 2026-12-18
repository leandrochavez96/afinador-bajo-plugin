#include "PluginProcessor.h"
#include "PluginEditor.h"

AfinadorProcessor::AfinadorProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    channelParam = apvts.getRawParameterValue ("channel");
    muteParam    = apvts.getRawParameterValue ("mute");
}

juce::AudioProcessorValueTreeState::ParameterLayout AfinadorProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "a4", 1 }, "La (A4)",
                                                             juce::NormalisableRange<float> (430.0f, 450.0f, 0.5f), 440.0f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "channel", 1 }, "Canal",
                                                              juce::StringArray { "Mezcla L+R", "Entrada 1 (L)", "Entrada 2 (R)" }, 0));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mute", 1 }, "Silenciar salida", false));
    return layout;
}

void AfinadorProcessor::prepareToPlay (double sampleRate, int)
{
    detector.prepare (sampleRate);
    envDecay = (float) std::exp (-1.0 / (0.3 * sampleRate));
    env = 0.0f;
}

bool AfinadorProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void AfinadorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = numIn; ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    if (numIn > 0)
    {
        const int mode = (int) channelParam->load();
        const float* L = buffer.getReadPointer (0);
        const float* R = numIn > 1 ? buffer.getReadPointer (1) : L;

        for (int i = 0; i < numSamples; ++i)
        {
            const float x = numIn == 1 ? L[i]
                          : mode == 1  ? L[i]
                          : mode == 2  ? R[i]
                                       : 0.5f * (L[i] + R[i]);
            detector.push (x);
            env = std::max (std::abs (x), env * envDecay);
        }
    }

    detectedHz.store (detector.getFrequency());
    level.store (env);

    if (muteParam->load() > 0.5f)
        buffer.clear();
}

void AfinadorProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void AfinadorProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* AfinadorProcessor::createEditor()
{
    return new AfinadorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AfinadorProcessor();
}

#include "PluginProcessor.h"
#include "PluginEditor.h"

AtenuadorVocalProcessor::AtenuadorVocalProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AtenuadorVocalProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>("hpfFreq", "Corte Graves (Hz)", 30.0f, 220.0f, 95.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("bodyDb", "Cuerpo 220Hz (dB)", -6.0f, 6.0f, 1.2f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("harshFreq", "Frec. Chillona (Hz)", 1800.0f, 6800.0f, 3400.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("harshQ", "Ancho Filtro (Q)", 1.0f, 6.0f, 2.6f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("threshDb", "Umbral Pico (dB)", -42.0f, -6.0f, -24.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("maxCutDb", "Atenuacion Max (dB)", 0.0f, 14.0f, 7.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("speedPct", "Velocidad (%)", 0.0f, 100.0f, 75.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("presenceDb", "Claridad 2.8kHz (dB)", -4.0f, 6.0f, 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("airDb", "Aire 10.5kHz (dB)", -4.0f, 6.0f, 1.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("outGainDb", "Salida (dB)", -12.0f, 12.0f, 0.0f));

    return { params.begin(), params.end() };
}

void AtenuadorVocalProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    dsp.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
}

void AtenuadorVocalProcessor::releaseResources() {}

bool AtenuadorVocalProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == mainOut;
}

void AtenuadorVocalProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    dsp.process(
        buffer,
        apvts.getRawParameterValue("hpfFreq")->load(),
        apvts.getRawParameterValue("bodyDb")->load(),
        apvts.getRawParameterValue("harshFreq")->load(),
        apvts.getRawParameterValue("harshQ")->load(),
        apvts.getRawParameterValue("threshDb")->load(),
        apvts.getRawParameterValue("maxCutDb")->load(),
        apvts.getRawParameterValue("speedPct")->load(),
        apvts.getRawParameterValue("presenceDb")->load(),
        apvts.getRawParameterValue("airDb")->load(),
        apvts.getRawParameterValue("outGainDb")->load()
    );
}

void AtenuadorVocalProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void AtenuadorVocalProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* AtenuadorVocalProcessor::createEditor()
{
    return new AtenuadorVocalEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AtenuadorVocalProcessor();
}

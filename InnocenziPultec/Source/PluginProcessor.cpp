#include "PluginProcessor.h"
#include "PluginEditor.h"

InnocenziPultecProcessor::InnocenziPultecProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
InnocenziPultecProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto knob = [&layout] (const char* id, const char* name, float def)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f), def));
    };
    auto selector = [&layout] (const char* id, const char* name, int max, int def)
    {
        layout.add (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { id, 1 }, name, 0, max, def));
    };
    selector ("lowFreq", "Low Freq", 3, 2);
    knob ("lowBoost", "Low Boost", 0.0f);
    knob ("lowAtten", "Low Atten", 0.0f);
    selector ("highFreq", "High Freq", 6, 3);
    knob ("highBoost", "High Boost", 0.0f);
    knob ("bandwidth", "Bandwidth", 5.0f);
    selector ("highAttenFreq", "High Atten Freq", 2, 1);
    knob ("highAtten", "High Atten", 0.0f);
    knob ("drive", "Drive", 3.0f);
    knob ("output", "Output", 5.0f);
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "in", 1 }, "In", true));
    return layout;
}

bool InnocenziPultecProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet()
        && ! layouts.getMainOutputChannelSet().isDisabled();
}

void InnocenziPultecProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    baseSampleRate = sr;
    preparedBlockSize = juce::jmax (1, samplesPerBlock);
    oversampler.initProcessing ((size_t) preparedBlockSize);
    oversampler.reset();
    setLatencySamples (juce::roundToInt (oversampler.getLatencyInSamples()));
    monoScratch.setSize (2, preparedBlockSize);
    dsp.init (sr * 4.0);
}

void InnocenziPultecProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (numSamples > preparedBlockSize)
    {
        preparedBlockSize = numSamples;
        oversampler.initProcessing ((size_t) preparedBlockSize);
        oversampler.reset();
    }
    auto runOversampled = [this] (juce::AudioBuffer<float>& buf)
    {
        auto osBlock = oversampler.processSamplesUp (juce::dsp::AudioBlock<float> (buf));
        if (*apvts.getRawParameterValue ("in") > 0.5f)
        {
            float* ptrs[2] = { osBlock.getChannelPointer (0), osBlock.getChannelPointer (1) };
            juce::AudioBuffer<float> osBuffer (ptrs, 2, (int) osBlock.getNumSamples());
            processChain (osBuffer);
        }
        auto outBlock = juce::dsp::AudioBlock<float> (buf);
        oversampler.processSamplesDown (outBlock);
    };
    if (buffer.getNumChannels() >= 2)
        runOversampled (buffer);
    else if (buffer.getNumChannels() == 1)
    {
        if (monoScratch.getNumSamples() < numSamples)
            monoScratch.setSize (2, numSamples, false, false, true);
        monoScratch.copyFrom (0, 0, buffer, 0, 0, numSamples);
        monoScratch.copyFrom (1, 0, buffer, 0, 0, numSamples);
        juce::AudioBuffer<float> stereoView (monoScratch.getArrayOfWritePointers(), 2, numSamples);
        runOversampled (stereoView);
        buffer.copyFrom (0, 0, monoScratch, 0, 0, numSamples);
    }
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);
}

void InnocenziPultecProcessor::processChain (juce::AudioBuffer<float>& buffer)
{
    pultec::Dsp::Params p;
    p.lowFreqSel   = (int) *apvts.getRawParameterValue ("lowFreq");
    p.lowBoost     = *apvts.getRawParameterValue ("lowBoost");
    p.lowAtten     = *apvts.getRawParameterValue ("lowAtten");
    p.highFreqSel  = (int) *apvts.getRawParameterValue ("highFreq");
    p.highBoost    = *apvts.getRawParameterValue ("highBoost");
    p.bandwidth    = *apvts.getRawParameterValue ("bandwidth");
    p.highAttenSel = (int) *apvts.getRawParameterValue ("highAttenFreq");
    p.highAtten    = *apvts.getRawParameterValue ("highAtten");
    p.drive        = *apvts.getRawParameterValue ("drive");
    p.output       = *apvts.getRawParameterValue ("output");
    dsp.setParams (p);

    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        dsp.process (left[i], right[i]);
}

juce::AudioProcessorEditor* InnocenziPultecProcessor::createEditor()
{
    return new InnocenziPultecEditor (*this);
}

void InnocenziPultecProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void InnocenziPultecProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new InnocenziPultecProcessor();
}

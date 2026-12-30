#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

// Target responses relative to SM7B (flat), dB at band centres:
// 60Hz shelf, 150, 400, 1k, 3k, 5k, 8k, 12k shelf.
// Derived from manufacturers' published curves: SM7B 50Hz-20kHz with gentle
// presence lift and soft HF taper; condensers extend lower and brighter;
// dynamics/ribbons darker with stronger proximity.
namespace
{
// First-order ADAA for asymmetric tanh warmth (antiderivative
// log(cosh(k(x+bias)))/k), on top of 4x oversampling.
float logCosh (float z)
{
    float a = std::abs (z);
    return a + std::log1p (std::exp (-2.0f * a)) - 0.6931471805599453f;
}
float asymTanhAdaa (float x, float k, float bias, float& prevX)
{
    float norm = std::tanh (k * (1.0f + bias)) - std::tanh (k * bias);
    float dx = x - prevX;
    float y = (std::abs (dx) < 1.0e-5f || k < 1.0e-4f)
        ? std::tanh (k * (x + bias))
        : (logCosh (k * (x + bias)) - logCosh (k * (prevX + bias))) / (k * dx);
    prevX = x;
    return (y - std::tanh (k * bias)) / juce::jmax (norm, 1.0e-6f);
}
struct Model
{
    const char* name;
    float curve[8];
    float warmth;      // harmonic drive amount
    float transient;   // + faster/brighter attack, - softer
};
const Model models[] = {
    { "SM7B (originale)",        { 0,    0,    0,    0,    0,    0,    0,    0    }, 0.00f,  0.0f },
    { "Neumann U87 Ai",          { 2.0f, 1.0f, -1.0f, 0,    1.5f, 2.5f, 3.0f, 2.0f }, 0.10f,  0.5f },
    { "Neumann U47 (tube)",      { 3.0f, 2.5f, 1.0f,  0,    1.0f, 1.5f, 1.0f, -1.0f}, 0.45f,  0.2f },
    { "Neumann U67 (tube)",      { 2.5f, 1.5f, 0.5f,  0,    0.5f, 1.0f, 0.5f, -2.0f}, 0.40f,  0.1f },
    { "AKG C414 XLII",           { 2.0f, 0.5f, -1.5f, 0,    3.0f, 3.5f, 4.0f, 3.5f }, 0.05f,  0.7f },
    { "AKG C12 (tube)",          { 2.0f, 1.0f, -0.5f, 0,    2.0f, 3.0f, 4.5f, 4.0f }, 0.35f,  0.6f },
    { "Telefunken ELA M 251",    { 2.5f, 1.5f, 0,     0,    1.5f, 2.5f, 3.5f, 3.0f }, 0.38f,  0.5f },
    { "Sony C800G (tube)",       { 2.0f, 0.5f, -1.0f, 0,    2.5f, 4.0f, 5.5f, 5.0f }, 0.30f,  0.8f },
    { "Rode NT1-A",              { 1.5f, 0,    -1.0f, 0,    2.0f, 3.5f, 5.0f, 4.5f }, 0.02f,  0.7f },
    { "Audio-Technica AT4040",   { 1.5f, 0.5f, -0.5f, 0,    1.5f, 2.5f, 3.5f, 3.0f }, 0.03f,  0.6f },
    { "Shure SM57",              { -2.0f,-1.0f,0,     0.5f, 3.5f, 4.0f, 1.0f, -3.0f}, 0.08f, -0.2f },
    { "Shure SM58",              { -1.5f,-0.5f,0,     0.5f, 3.0f, 3.5f, 0.5f, -3.5f}, 0.08f, -0.2f },
    { "Sennheiser MD421",        { 1.0f, 0.5f, 0,     0,    2.0f, 3.0f, 2.0f, -1.5f}, 0.06f, -0.1f },
    { "Electro-Voice RE20",      { 1.5f, 0.5f, -0.5f, 0,    1.0f, 1.5f, 0.5f, -2.5f}, 0.05f, -0.1f },
    { "Royer R-121 (ribbon)",    { 3.5f, 3.0f, 1.5f,  0,    -1.0f,-2.5f,-4.5f,-7.0f}, 0.15f, -0.7f },
    { "Coles 4038 (ribbon)",     { 3.0f, 2.5f, 1.5f,  0.5f, -0.5f,-2.0f,-4.0f,-6.5f}, 0.12f, -0.8f },
    { "RCA 77-DX (ribbon)",      { 2.5f, 2.0f, 1.0f,  0.5f, 0,    -1.5f,-3.5f,-6.0f}, 0.18f, -0.7f },
};
const double bandFreq[8] = { 60, 150, 400, 1000, 3000, 5000, 8000, 12000 };
const double bandQ[8]    = { 0.7, 0.9, 0.9, 0.9, 0.8, 0.9, 0.9, 0.7 };
} // namespace

int InnocenziMicModellerProcessor::numModels() { return (int) (sizeof (models) / sizeof (models[0])); }
const char* InnocenziMicModellerProcessor::modelName (int i)
{
    return models[juce::jlimit (0, numModels() - 1, i)].name;
}

void InnocenziMicModellerProcessor::Biquad::setPeak (double sr, double f, double q, double gainDb)
{
    double A = std::pow (10.0, gainDb / 40.0);
    double w = 2.0 * juce::MathConstants<double>::pi * f / sr;
    double alpha = std::sin (w) / (2.0 * q);
    double cw = std::cos (w);
    double a0 = 1.0 + alpha / A;
    b0 = (float) ((1.0 + alpha * A) / a0);
    b1 = (float) ((-2.0 * cw) / a0);
    b2 = (float) ((1.0 - alpha * A) / a0);
    a1 = (float) ((-2.0 * cw) / a0);
    a2 = (float) ((1.0 - alpha / A) / a0);
}

void InnocenziMicModellerProcessor::Biquad::setShelf (double sr, double f, double q, double gainDb, bool high)
{
    double A = std::pow (10.0, gainDb / 40.0);
    double w = 2.0 * juce::MathConstants<double>::pi * f / sr;
    double alpha = std::sin (w) / (2.0 * q);
    double cw = std::cos (w);
    double sq = 2.0 * std::sqrt (A) * alpha;
    double a0, bb0, bb1, bb2, aa1, aa2;
    if (! high)
    {
        bb0 = A * ((A + 1) - (A - 1) * cw + sq);
        bb1 = 2 * A * ((A - 1) - (A + 1) * cw);
        bb2 = A * ((A + 1) - (A - 1) * cw - sq);
        a0  = (A + 1) + (A - 1) * cw + sq;
        aa1 = -2 * ((A - 1) + (A + 1) * cw);
        aa2 = (A + 1) + (A - 1) * cw - sq;
    }
    else
    {
        bb0 = A * ((A + 1) + (A - 1) * cw + sq);
        bb1 = -2 * A * ((A - 1) + (A + 1) * cw);
        bb2 = A * ((A + 1) + (A - 1) * cw - sq);
        a0  = (A + 1) - (A - 1) * cw + sq;
        aa1 = 2 * ((A - 1) - (A + 1) * cw);
        aa2 = (A + 1) - (A - 1) * cw - sq;
    }
    b0 = (float) (bb0 / a0); b1 = (float) (bb1 / a0); b2 = (float) (bb2 / a0);
    a1 = (float) (aa1 / a0); a2 = (float) (aa2 / a0);
}

InnocenziMicModellerProcessor::InnocenziMicModellerProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
InnocenziMicModellerProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "model", 1 }, "Modello", 0, numModels() - 1, 1));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "amount", 1 }, "Amount",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "proximity", 1 }, "Proximity",
        juce::NormalisableRange<float> (-6.0f, 12.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "air", 1 }, "Air",
        juce::NormalisableRange<float> (-6.0f, 6.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "in", 1 }, "In", true));
    return layout;
}

bool InnocenziMicModellerProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet()
        && ! layouts.getMainOutputChannelSet().isDisabled();
}

void InnocenziMicModellerProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    baseSampleRate = sr;
    sampleRate = sr * 4.0;
    currentModel = -1;
    currentAmount = -1.0f;
    preparedBlockSize = juce::jmax (1, samplesPerBlock);
    oversampler.initProcessing ((size_t) preparedBlockSize);
    oversampler.reset();
    setLatencySamples (juce::roundToInt (oversampler.getLatencyInSamples()));
    monoScratch.setSize (2, preparedBlockSize);
    for (auto& ch : adaaPrev) for (auto& v : ch) v = 0.0f;
    airLp[0] = airLp[1] = 0.0f;
    micTxLf[0] = micTxLf[1] = 0.0f;
    envFast[0] = envFast[1] = envSlow[0] = envSlow[1] = 0.0f;
}

void InnocenziMicModellerProcessor::updateModel (int model, float amount, float proximityDb)
{
    const Model& m = models[juce::jlimit (0, numModels() - 1, model)];
    float scale = amount / 100.0f;
    for (int i = 0; i < kBands; ++i)
    {
        double g = m.curve[i] * scale;
        if (i == 0) bands[i].setShelf (sampleRate, bandFreq[i], bandQ[i], g, false);
        else if (i == kBands - 1) bands[i].setShelf (sampleRate, bandFreq[i], bandQ[i], g, true);
        else bands[i].setPeak (sampleRate, bandFreq[i], bandQ[i], g);
    }
    proximityFilter.setShelf (sampleRate, 180.0, 0.7, proximityDb, false);
    currentModel = model;
    currentAmount = amount;
}

void InnocenziMicModellerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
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

void InnocenziMicModellerProcessor::processChain (juce::AudioBuffer<float>& buffer)
{
    sampleRate = baseSampleRate * 4.0;
    int model = (int) *apvts.getRawParameterValue ("model");
    float amount = *apvts.getRawParameterValue ("amount");
    float prox = *apvts.getRawParameterValue ("proximity");
    float air = *apvts.getRawParameterValue ("air");
    float outDb = *apvts.getRawParameterValue ("output");
    if (model != currentModel || std::abs (amount - currentAmount) > 0.05f)
        updateModel (model, amount, prox);
    else
        proximityFilter.setShelf (sampleRate, 180.0, 0.7, prox, false);

    const Model& m = models[juce::jlimit (0, numModels() - 1, model)];
    float warmth = m.warmth * (amount / 100.0f);
    float transient = m.transient * (amount / 100.0f);
    float outGain = juce::Decibels::decibelsToGain (outDb);
    float airGain = juce::Decibels::decibelsToGain (air) - 1.0f;
    float fastCoef = (float) std::exp (-1.0 / (0.0015 * sampleRate));
    float slowCoef = (float) std::exp (-1.0 / (0.045 * sampleRate));

    int channels = juce::jmin (2, buffer.getNumChannels());
    for (int ch = 0; ch < channels; ++ch)
    {
        float* data = buffer.getWritePointer (ch);
        float airAlpha = 1.0f - (float) std::exp (-2.0 * juce::MathConstants<double>::pi * 10000.0 / sampleRate);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float x = data[i];
            for (auto& b : bands) x = b.process (x, ch);
            x = proximityFilter.process (x, ch);
            // air: gentle HF lift above ~10kHz via one-pole difference
            airLp[ch] += airAlpha * (x - airLp[ch]);
            x += (x - airLp[ch]) * airGain * 0.6f;
            // transient character: fast vs slow envelope difference
            float ax = std::abs (x);
            envFast[ch] = fastCoef * envFast[ch] + (1 - fastCoef) * ax;
            envSlow[ch] = slowCoef * envSlow[ch] + (1 - slowCoef) * ax;
            float attack = envFast[ch] - envSlow[ch];
            x *= 1.0f + transient * juce::jlimit (-0.6f, 0.6f, attack * 2.2f);
            // tube/dynamic warmth: asymmetric soft saturation
            if (warmth > 0.001f)
            {
                float drive = 1.0f + warmth * 1.6f;
                float bias = warmth * 0.12f;
                x = asymTanhAdaa (x, drive, bias, adaaPrev[ch][0])
                    * std::tanh (drive) / std::tanh (drive * 0.9f) * 0.9f;
                // second stage: output transformer / tube makeup
                x = asymTanhAdaa (x, 0.35f + warmth * 0.7f, bias * 0.6f, adaaPrev[ch][1]);
                // transformer core: LF saturates first, scaled by model warmth
                float txC = (float) std::exp (-1.0 / (0.00065 * sampleRate));
                micTxLf[ch] = txC * micTxLf[ch] + (1.0f - txC) * x;
                float txHf = x - micTxLf[ch];
                x = asymTanhAdaa (micTxLf[ch] * (1.0f + warmth * 1.3f),
                                  0.5f + warmth * 1.2f, 0.06f, adaaPrev[ch][2]) * 0.94f
                  + asymTanhAdaa (txHf, 0.3f + warmth * 0.5f, 0.02f, adaaPrev[ch][3]);
            }
            data[i] = x * outGain;
        }
    }
}

juce::AudioProcessorEditor* InnocenziMicModellerProcessor::createEditor()
{
    return new InnocenziMicModellerEditor (*this);
}

void InnocenziMicModellerProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void InnocenziMicModellerProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new InnocenziMicModellerProcessor();
}

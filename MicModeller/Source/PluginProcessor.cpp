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
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "roomOn", 1 }, "Room On", false));
    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "room", 1 }, "Room", 0, 2, 1));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dryWet", 1 }, "Dry/Wet",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f));
    return layout;
}

bool InnocenziMicModellerProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet()
        && ! layouts.getMainOutputChannelSet().isDisabled();
}

void InnocenziMicModellerProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    currentModel = -1;
    currentRoom = -1;
    predelayBuf.assign ((size_t) (sr * 0.25), 0.0f);
    predelayPos = 0;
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
    if (! *apvts.getRawParameterValue ("in"))
        return;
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
        float hpState = 0.0f;
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            float x = data[i];
            for (auto& b : bands) x = b.process (x, ch);
            x = proximityFilter.process (x, ch);
            // air: gentle HF lift above ~10kHz via one-pole difference
            hpState += 0.18f * (x - hpState);
            x += (x - hpState) * airGain * 0.6f;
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
                x = (std::tanh (drive * (x + bias)) - std::tanh (drive * bias))
                    / std::tanh (drive * 0.9f) * 0.9f;
            }
            data[i] = x * outGain;
        }
    }
    // ---- Room simulation (Sunset Sound / Abbey Road / Sound City) ----
    if (*apvts.getRawParameterValue ("roomOn") || *apvts.getRawParameterValue ("dryWet") > 0.5f)
    {
        struct RoomPreset { double sizeScale; double rt60; float damping; double predelayMs; float brightness; };
        // Sunset chamber 15x5x5 ft, decay ~3.5s, bright reflective paint;
        // Abbey Road Studio Two large live room, RT60 ~0.9s + tiled chamber bloom;
        // Sound City Studio A 32x24x14 ft concrete/wood, RT60 ~1.8s.
        static const RoomPreset rooms[3] = {
            { 0.55, 3.2, 0.28f, 8.0,  0.85f },  // Sunset Sound chamber
            { 1.45, 1.6, 0.42f, 28.0, 0.65f },  // Abbey Road Studio Two
            { 1.00, 1.9, 0.35f, 18.0, 0.75f },  // Sound City Studio A
        };
        int roomIdx = juce::jlimit (0, 2, (int) *apvts.getRawParameterValue ("room"));
        const RoomPreset& rp = rooms[roomIdx];
        if (roomIdx != currentRoom)
        {
            static const double baseMs[8] = { 29.7, 37.1, 41.1, 43.7, 47.3, 53.9, 59.3, 67.7 };
            for (int i = 0; i < 8; ++i)
            {
                size_t len = (size_t) juce::jmax (16.0, baseMs[i] * rp.sizeScale * sampleRate / 1000.0);
                roomLines[(size_t)i].buf.assign (len, 0.0f);
                roomLines[(size_t)i].pos = 0;
                roomLines[(size_t)i].lp = 0.0f;
            }
            currentRoom = roomIdx;
        }
        float wet = *apvts.getRawParameterValue ("dryWet") / 100.0f;
        float dryGain = std::cos (wet * juce::MathConstants<float>::halfPi);
        float wetGain = std::sin (wet * juce::MathConstants<float>::halfPi);
        size_t preLen = (size_t) juce::jlimit (1.0, (double) predelayBuf.size() - 1,
                                               rp.predelayMs * sampleRate / 1000.0);
        int n = buffer.getNumSamples();
        for (int i = 0; i < n; ++i)
        {
            float inL = buffer.getSample (0, i);
            float inR = channels > 1 ? buffer.getSample (1, i) : inL;
            float mono = 0.5f * (inL + inR);
            float delayed = predelayBuf[(predelayPos + predelayBuf.size() - preLen) % predelayBuf.size()];
            predelayBuf[predelayPos] = mono;
            predelayPos = (predelayPos + 1) % predelayBuf.size();
            float outs[8];
            float sum = 0.0f;
            for (int k = 0; k < 8; ++k)
            {
                auto& line = roomLines[(size_t)k];
                outs[k] = line.buf[line.pos];
                sum += outs[k];
            }
            float feedbackBase = (float) std::pow (10.0, -3.0 * 0.045 * rp.sizeScale / rp.rt60);
            for (int k = 0; k < 8; ++k)
            {
                auto& line = roomLines[(size_t)k];
                float mixed = (2.0f * outs[k] - sum * 0.25f); // Householder-ish mix
                line.lp += (1.0f - rp.damping) * (mixed - line.lp);
                float bright = mixed * rp.brightness + line.lp * (1.0f - rp.brightness);
                line.buf[line.pos] = delayed * 0.35f + bright * feedbackBase;
                line.pos = (line.pos + 1) % line.buf.size();
            }
            float wetL = 0.25f * (outs[0] + outs[2] + outs[4] + outs[6]);
            float wetR = 0.25f * (outs[1] + outs[3] + outs[5] + outs[7]);
            buffer.setSample (0, i, inL * dryGain + wetL * wetGain * 1.6f);
            if (channels > 1)
                buffer.setSample (1, i, inR * dryGain + wetR * wetGain * 1.6f);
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

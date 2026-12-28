#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> ("depth", "Depth", 0.0f, 100.0f, 45.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("detail", "Detail", 0.0f, 100.0f, 50.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("mix", "Mix", 0.0f, 100.0f, 100.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("maxCut", "Max Cut dB", 1.0f, 24.0f, 12.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> ("soft", "Soft Mode", true));
    layout.add (std::make_unique<juce::AudioParameterBool> ("in", "In", true));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tilt", "Tilt", -100.0f, 100.0f, 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("attack", "Attack ms", 0.5f, 50.0f, 4.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("release", "Release ms", 10.0f, 600.0f, 90.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("stereoLink", "Stereo Link", 0.0f, 100.0f, 100.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("lowFreq", "Low Freq Hz", 40.0f, 2000.0f, 90.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("highFreq", "High Freq Hz", 2000.0f, 20000.0f, 16000.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> ("delta", "Delta Listen", false));
    layout.add (std::make_unique<juce::AudioParameterBool> ("lowLatency", "Low Latency", true));
    for (int i = 0; i < 4; ++i)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> ("nodeFreq" + juce::String (i), "Node " + juce::String (i+1) + " Freq", 60.0f, 18000.0f, 250.0f * (float) (1 << (i*2))));
        layout.add (std::make_unique<juce::AudioParameterFloat> ("nodeGain" + juce::String (i), "Node " + juce::String (i+1) + " Amount", -100.0f, 100.0f, 0.0f));
    }
    return layout;
}

InnocenziSootheProcessor::InnocenziSootheProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", makeLayout())
{
    for (auto& a : bandReductionDb) a.store (0.0f);
    for (auto& a : bandLevelDb) a.store (-90.0f);
}

bool InnocenziSootheProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto in = layouts.getMainInputChannelSet();
    auto out = layouts.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void InnocenziSootheProcessor::updatePeakCoeffs (Band& b, float gainDb)
{
    float A = std::pow (10.0f, gainDb / 40.0f);
    float w0 = juce::MathConstants<float>::twoPi * b.freq / (float) sr;
    float alpha = std::sin (w0) / (2.0f * b.q);
    float cw = std::cos (w0);
    float a0 = 1.0f + alpha / A;
    float b0 = (1.0f + alpha * A) / a0;
    float b1 = (-2.0f * cw) / a0;
    float b2 = (1.0f - alpha * A) / a0;
    float a1 = (-2.0f * cw) / a0;
    float a2 = (1.0f - alpha / A) / a0;
    for (auto& p : b.peak) { p.b0=b0; p.b1=b1; p.b2=b2; p.a1=a1; p.a2=a2; }
}

void InnocenziSootheProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    float fMin = 90.0f, fMax = 16000.0f;
    for (int i = 0; i < numBands; ++i)
    {
        auto& b = bands[(size_t) i];
        float t = (float) i / (float) (numBands - 1);
        b.freq = fMin * std::pow (fMax / fMin, t);
        b.q = 2.2f;
        b.env = 0; b.gainDb = 0;
        // detector bandpass (constant 0 dB peak gain)
        float w0 = juce::MathConstants<float>::twoPi * b.freq / (float) sr;
        float alpha = std::sin (w0) / (2.0f * 1.4f);
        float cw = std::cos (w0);
        float a0 = 1.0f + alpha;
        for (auto& d : b.detector)
        {
            d.b0 = alpha / a0; d.b1 = 0; d.b2 = -alpha / a0;
            d.a1 = (-2.0f * cw) / a0; d.a2 = (1.0f - alpha) / a0;
            d.reset();
        }
        for (auto& p : b.peak) p.reset();
        updatePeakCoeffs (b, 0.0f);
    }
    broadbandEnv = 0;
}

void InnocenziSootheProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    if (! apvts.getRawParameterValue ("in")->load())
        return;
    const float depth = apvts.getRawParameterValue ("depth")->load() / 100.0f;
    const float detail = apvts.getRawParameterValue ("detail")->load() / 100.0f;
    const float mix = apvts.getRawParameterValue ("mix")->load() / 100.0f;
    const float maxCut = apvts.getRawParameterValue ("maxCut")->load();
    const bool soft = apvts.getRawParameterValue ("soft")->load() > 0.5f;
    const float tilt = apvts.getRawParameterValue ("tilt")->load() / 100.0f;
    const float attackMs = apvts.getRawParameterValue ("attack")->load();
    const float releaseMs = apvts.getRawParameterValue ("release")->load();
    const float lowFreq = apvts.getRawParameterValue ("lowFreq")->load();
    const float highFreq = apvts.getRawParameterValue ("highFreq")->load();
    const bool delta = apvts.getRawParameterValue ("delta")->load() > 0.5f;
    const bool lowLatency = apvts.getRawParameterValue ("lowLatency")->load() > 0.5f;
    float nodeFreq[4], nodeGain[4];
    for (int i = 0; i < 4; ++i)
    {
        nodeFreq[i] = apvts.getRawParameterValue ("nodeFreq" + juce::String (i))->load();
        nodeGain[i] = apvts.getRawParameterValue ("nodeGain" + juce::String (i))->load() / 100.0f;
    }

    // dry copy for mix
    juce::AudioBuffer<float> dry (numCh, numSamples);
    for (int ch = 0; ch < numCh; ++ch)
        dry.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    // detection on mono sum, in small hops
    const int hop = lowLatency ? 32 : 256;
    const float atk = std::exp (-1.0f / ((attackMs * 0.001f) * (float) sr));
    const float rel = std::exp (-1.0f / ((releaseMs * 0.001f) * (float) sr));
    const float gainSmooth = std::exp (-(float) hop / (0.012f * (float) sr));

    for (int start = 0; start < numSamples; start += hop)
    {
        int len = juce::jmin (hop, numSamples - start);
        // update envelopes
        for (int n = 0; n < len; ++n)
        {
            float mono = 0;
            for (int ch = 0; ch < numCh; ++ch)
                mono += dry.getSample (ch, start + n);
            mono /= (float) numCh;
            float a = std::abs (mono);
            broadbandEnv = a > broadbandEnv ? atk * broadbandEnv + (1-atk) * a
                                            : rel * broadbandEnv + (1-rel) * a;
            for (auto& b : bands)
            {
                float d = std::abs (b.detector[0].process (mono));
                b.env = d > b.env ? atk * b.env + (1-atk) * d
                                  : rel * b.env + (1-rel) * d;
            }
        }
        // local average (neighbours) in dB
        std::array<float, numBands> lvlDb {};
        for (int i = 0; i < numBands; ++i)
            lvlDb[(size_t)i] = 20.0f * std::log10 (bands[(size_t)i].env + 1e-9f);
        float bbDb = 20.0f * std::log10 (broadbandEnv + 1e-9f);
        float worst = 0;
        for (int i = 0; i < numBands; ++i)
        {
            int span = detail > 0.66f ? 1 : (detail > 0.33f ? 2 : 3);
            float sum = 0; int cnt = 0;
            for (int j = i - span; j <= i + span; ++j)
                if (j >= 0 && j < numBands && j != i) { sum += lvlDb[(size_t)j]; ++cnt; }
            float localAvg = cnt ? sum / (float) cnt : lvlDb[(size_t)i];
            float excess = lvlDb[(size_t)i] - localAvg;   // resonance above neighbours
            float threshold = soft ? (6.0f - depth * 4.0f) : (10.0f - depth * 7.0f);
            // gate: ignore when signal is quiet (soft tracks level, hard fixed)
            float gate = soft ? (bbDb - 45.0f) : -42.0f;
            float over = excess - threshold;
            float target = 0;
            float bandFreq = bands[(size_t)i].freq;
            float tiltWeight = 1.0f + tilt * (std::log2 (bandFreq / 1000.0f) / 4.0f);
            float nodeWeight = 1.0f;
            for (int nd = 0; nd < 4; ++nd)
            {
                float dist = std::abs (std::log2 (bandFreq / nodeFreq[nd]));
                nodeWeight += nodeGain[nd] * std::exp (-dist * dist * 2.0f);
            }
            if (over > 0 && lvlDb[(size_t)i] > gate
                && bandFreq >= lowFreq && bandFreq <= highFreq)
                target = -juce::jmin (maxCut, over * (0.4f + depth * 1.1f)
                                             * juce::jmax (0.0f, tiltWeight)
                                             * juce::jmax (0.0f, nodeWeight));
            auto& b = bands[(size_t)i];
            b.q = 1.2f + detail * 3.3f;                    // Detail: narrower cuts
            b.gainDb = gainSmooth * b.gainDb + (1.0f - gainSmooth) * target;
            if (std::abs (b.gainDb) > 0.01f || std::abs (target) > 0.01f)
                updatePeakCoeffs (b, b.gainDb);
            bandReductionDb[(size_t)i].store (b.gainDb);
            bandLevelDb[(size_t)i].store (lvlDb[(size_t)i]);
            worst = juce::jmin (worst, b.gainDb);
        }
        maxReductionDb.store (worst);
        // apply peaking cuts
        for (int ch = 0; ch < numCh; ++ch)
        {
            float* data = buffer.getWritePointer (ch, start);
            for (int n = 0; n < len; ++n)
            {
                float x = data[n];
                for (auto& b : bands)
                    if (b.gainDb < -0.02f)
                        x = b.peak[ch].process (x);
                data[n] = x;
            }
        }
    }
    if (delta)
    {
        for (int ch = 0; ch < numCh; ++ch)
        {
            float* wet = buffer.getWritePointer (ch);
            const float* d = dry.getReadPointer (ch);
            for (int n = 0; n < numSamples; ++n)
                wet[n] = (d[n] - wet[n]) * 2.0f;   // listen to what is removed
        }
    }
    else if (mix < 0.999f)
        for (int ch = 0; ch < numCh; ++ch)
        {
            float* wet = buffer.getWritePointer (ch);
            const float* d = dry.getReadPointer (ch);
            for (int n = 0; n < numSamples; ++n)
                wet[n] = d[n] * (1.0f - mix) + wet[n] * mix;
        }
}

juce::AudioProcessorEditor* InnocenziSootheProcessor::createEditor()
{
    return new InnocenziSootheEditor (*this);
}
void InnocenziSootheProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}
void InnocenziSootheProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new InnocenziSootheProcessor();
}

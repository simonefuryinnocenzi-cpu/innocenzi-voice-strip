#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <NAM/get_dsp.h>
#include <cmath>

namespace
{
float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
using APF = juce::AudioParameterFloat;
using APB = juce::AudioParameterBool;
juce::NormalisableRange<float> dbRange (float lo, float hi)
{
    return { lo, hi, 0.1f };
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout
InnocenziNeuralConsoleProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&p] (auto param) { p.push_back (std::move (param)); };
    add (std::make_unique<APF> ("input", "Input", dbRange (-24, 24), 0.0f));
    add (std::make_unique<APF> ("output", "Output", dbRange (-24, 24), 0.0f));
    add (std::make_unique<APF> ("satDrive", "Saturation Drive", dbRange (-24, 24), 0.0f));
    add (std::make_unique<APF> ("satMix", "Saturation Mix", dbRange (0, 100), 100.0f));
    add (std::make_unique<APF> ("satLevel", "Saturation Level", dbRange (-24, 24), 0.0f));
    add (std::make_unique<APB> ("satIn", "Saturation In", true));
    add (std::make_unique<APF> ("compDrive", "Compressor Drive", dbRange (-24, 24), 0.0f));
    add (std::make_unique<APF> ("compMix", "Compressor Mix", dbRange (0, 100), 100.0f));
    add (std::make_unique<APF> ("compLevel", "Compressor Level", dbRange (-24, 24), 0.0f));
    add (std::make_unique<APB> ("compIn", "Compressor In", true));
    add (std::make_unique<APF> ("eqLow", "EQ Low", dbRange (-15, 15), 0.0f));
    add (std::make_unique<APF> ("eqMid", "EQ Mid", dbRange (-15, 15), 0.0f));
    add (std::make_unique<APF> ("eqHigh", "EQ High", dbRange (-15, 15), 0.0f));
    add (std::make_unique<APF> ("width", "Width", dbRange (0, 200), 100.0f));
    add (std::make_unique<APF> ("ceiling", "Limiter Ceiling", dbRange (-12, 0), -0.3f));
    add (std::make_unique<APF> ("release", "Limiter Release",
                                juce::NormalisableRange<float> (10.0f, 1000.0f, 1.0f, 0.35f), 100.0f));
    add (std::make_unique<APB> ("masterIn", "Master In", true));
    return { p.begin(), p.end() };
}

InnocenziNeuralConsoleProcessor::InnocenziNeuralConsoleProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

bool InnocenziNeuralConsoleProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto in = layouts.getMainInputChannelSet();
    auto out = layouts.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono()
                         || in == juce::AudioChannelSet::stereo());
}

void InnocenziNeuralConsoleProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    hostRate = sampleRate;
    maxBlock = samplesPerBlock;
    limiterGain = 1.0f;
    lastEq[0] = lastEq[1] = lastEq[2] = 999.0f;
    const juce::SpinLock::ScopedLockType lock (slotLock);
    for (auto& slot : slots)
    {
        slot.resetStreaming();
        int modelBlock = (int) std::ceil (samplesPerBlock * slot.modelRate / hostRate) + 64;
        for (int ch = 0; ch < 2; ++ch)
        {
            slot.modelIn[ch].assign ((size_t) modelBlock, 0.0f);
            slot.modelOut[ch].assign ((size_t) modelBlock, 0.0f);
            slot.wet[ch].assign ((size_t) samplesPerBlock, 0.0f);
            slot.dry[ch].assign ((size_t) samplesPerBlock, 0.0f);
            slot.driven[ch].assign ((size_t) samplesPerBlock, 0.0f);
            if (slot.dsp[ch] != nullptr)
                slot.dsp[ch]->Reset (slot.modelRate, modelBlock);
        }
    }
    updateLatency();
}

void InnocenziNeuralConsoleProcessor::updateLatency()
{
    int latency = 0;
    for (auto& slot : slots)
        if (slot.loaded() && std::abs (slot.modelRate - hostRate) > 1.0)
            latency += 4; // Lagrange in+out, ~2 samples each way
    setLatencySamples (latency);
}

bool InnocenziNeuralConsoleProcessor::loadModel (int slotIndex, const juce::File& file,
                                                 juce::String& error)
{
    try
    {
        auto text = file.loadFileAsString();
        if (text.isEmpty())
        {
            error = "File vuoto o illeggibile";
            return false;
        }
        auto json = nlohmann::json::parse (text.toStdString());
        nam::dspData returned;
        auto left = nam::get_dsp (json, returned);
        nam::dspData copy = returned; // weights may be consumed by construction
        auto right = nam::get_dsp (copy);
        double rate = returned.expected_sample_rate > 0 ? returned.expected_sample_rate : 48000.0;
        int modelBlock = (int) std::ceil (maxBlock * rate / hostRate) + 64;
        left->Reset (rate, modelBlock);  // includes prewarm
        right->Reset (rate, modelBlock);

        const juce::SpinLock::ScopedLockType lock (slotLock);
        auto& slot = slots[slotIndex];
        slot.dsp[0] = std::move (left);
        slot.dsp[1] = std::move (right);
        slot.modelRate = rate;
        slot.name = file.getFileNameWithoutExtension();
        slot.path = file.getFullPathName();
        slot.architecture = juce::String (returned.architecture);
        slot.resetStreaming();
        for (int ch = 0; ch < 2; ++ch)
        {
            slot.modelIn[ch].assign ((size_t) modelBlock, 0.0f);
            slot.modelOut[ch].assign ((size_t) modelBlock, 0.0f);
            slot.wet[ch].assign ((size_t) maxBlock, 0.0f);
            slot.dry[ch].assign ((size_t) maxBlock, 0.0f);
            slot.driven[ch].assign ((size_t) maxBlock, 0.0f);
        }
        updateLatency();
        return true;
    }
    catch (const std::exception& e)
    {
        error = juce::String (e.what());
        return false;
    }
}

void InnocenziNeuralConsoleProcessor::clearModel (int slotIndex)
{
    const juce::SpinLock::ScopedLockType lock (slotLock);
    auto& slot = slots[slotIndex];
    slot.dsp[0].reset();
    slot.dsp[1].reset();
    slot.name.clear();
    slot.path.clear();
    slot.architecture.clear();
    slot.resetStreaming();
    updateLatency();
}

juce::String InnocenziNeuralConsoleProcessor::getModelName (int slot) const
{
    return slots[slot].name;
}

juce::String InnocenziNeuralConsoleProcessor::getModelInfo (int slot) const
{
    if (! slots[slot].loaded())
        return {};
    return slots[slot].architecture + " - "
           + juce::String ((int) (slots[slot].modelRate / 1000.0)) + " kHz";
}

void InnocenziNeuralConsoleProcessor::processSlot (Slot& slot,
                                                   juce::AudioBuffer<float>& buffer,
                                                   float driveDb, float mix01, float levelDb)
{
    const int n = buffer.getNumSamples();
    const int chans = juce::jmin (2, buffer.getNumChannels());
    const float drive = dbToGain (driveDb);
    const float level = dbToGain (levelDb);
    const bool resample = std::abs (slot.modelRate - hostRate) > 1.0;

    int m = n;
    if (resample)
    {
        slot.totalHost += n;
        long long target = std::llround ((double) slot.totalHost * slot.modelRate / hostRate);
        m = (int) juce::jlimit (0LL, (long long) slot.modelIn[0].size(), target - slot.totalModel);
        slot.totalModel += m;
    }

    for (int ch = 0; ch < chans; ++ch)
    {
        const float* in = buffer.getReadPointer (ch);
        std::copy (in, in + n, slot.dry[ch].begin());
        if (resample)
        {
            for (int i = 0; i < n; ++i) slot.driven[ch][(size_t) i] = in[i] * drive;
            slot.inInterp[ch].process (hostRate / slot.modelRate, slot.driven[ch].data(),
                                       slot.modelIn[ch].data(), m, n, 0);
        }
        else
        {
            for (int i = 0; i < n; ++i)
                slot.modelIn[ch][(size_t) i] = in[i] * drive;
        }
        float* inPtr = slot.modelIn[ch].data();
        float* outPtr = slot.modelOut[ch].data();
        slot.dsp[ch]->process (&inPtr, &outPtr, m);
        if (resample)
            slot.outInterp[ch].process (slot.modelRate / hostRate, slot.modelOut[ch].data(),
                                        slot.wet[ch].data(), n, m, 0);
        else
            std::copy (slot.modelOut[ch].begin(), slot.modelOut[ch].begin() + n,
                       slot.wet[ch].begin());

        float* out = buffer.getWritePointer (ch);
        for (int i = 0; i < n; ++i)
            out[i] = slot.dry[ch][(size_t) i] * (1.0f - mix01)
                     + slot.wet[ch][(size_t) i] * level * mix01;
    }
}

void InnocenziNeuralConsoleProcessor::Biquad::set (double sr, int type, double freq,
                                                   double q, double gainDb)
{
    // RBJ cookbook: type 0 low shelf, 1 peaking, 2 high shelf
    double A = std::pow (10.0, gainDb / 40.0);
    double w = 2.0 * juce::MathConstants<double>::pi * freq / sr;
    double alpha = std::sin (w) / (2.0 * q);
    double cw = std::cos (w), sqA = std::sqrt (A);
    double b0_, b1_, b2_, a0, a1_, a2_;
    if (type == 1)
    {
        b0_ = 1 + alpha * A; b1_ = -2 * cw; b2_ = 1 - alpha * A;
        a0 = 1 + alpha / A;  a1_ = -2 * cw; a2_ = 1 - alpha / A;
    }
    else if (type == 0)
    {
        b0_ = A * ((A + 1) - (A - 1) * cw + 2 * sqA * alpha);
        b1_ = 2 * A * ((A - 1) - (A + 1) * cw);
        b2_ = A * ((A + 1) - (A - 1) * cw - 2 * sqA * alpha);
        a0 = (A + 1) + (A - 1) * cw + 2 * sqA * alpha;
        a1_ = -2 * ((A - 1) + (A + 1) * cw);
        a2_ = (A + 1) + (A - 1) * cw - 2 * sqA * alpha;
    }
    else
    {
        b0_ = A * ((A + 1) + (A - 1) * cw + 2 * sqA * alpha);
        b1_ = -2 * A * ((A - 1) + (A + 1) * cw);
        b2_ = A * ((A + 1) + (A - 1) * cw - 2 * sqA * alpha);
        a0 = (A + 1) - (A - 1) * cw + 2 * sqA * alpha;
        a1_ = 2 * ((A - 1) - (A + 1) * cw);
        a2_ = (A + 1) - (A - 1) * cw - 2 * sqA * alpha;
    }
    b0 = (float) (b0_ / a0); b1 = (float) (b1_ / a0); b2 = (float) (b2_ / a0);
    a1 = (float) (a1_ / a0); a2 = (float) (a2_ / a0);
}

void InnocenziNeuralConsoleProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                    juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto param = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    if (param ("masterIn") < 0.5f)
        return;

    const int n = buffer.getNumSamples();
    const int chans = buffer.getNumChannels();
    buffer.applyGain (dbToGain (param ("input")));

    {
        const juce::SpinLock::ScopedTryLockType lock (slotLock);
        if (lock.isLocked())
        {
            if (slots[0].loaded() && param ("satIn") > 0.5f)
                processSlot (slots[0], buffer, param ("satDrive"),
                             param ("satMix") / 100.0f, param ("satLevel"));
            if (slots[1].loaded() && param ("compIn") > 0.5f)
                processSlot (slots[1], buffer, param ("compDrive"),
                             param ("compMix") / 100.0f, param ("compLevel"));
        }
    }

    float eqVals[3] = { param ("eqLow"), param ("eqMid"), param ("eqHigh") };
    if (eqVals[0] != lastEq[0] || eqVals[1] != lastEq[1] || eqVals[2] != lastEq[2])
    {
        eqLow.set (hostRate, 0, 120.0, 0.707, eqVals[0]);
        eqMid.set (hostRate, 1, 1000.0, 0.9, eqVals[1]);
        eqHigh.set (hostRate, 2, 8000.0, 0.707, eqVals[2]);
        lastEq[0] = eqVals[0]; lastEq[1] = eqVals[1]; lastEq[2] = eqVals[2];
    }
    for (int ch = 0; ch < chans; ++ch)
    {
        float* d = buffer.getWritePointer (ch);
        int c = juce::jmin (ch, 1);
        for (int i = 0; i < n; ++i)
            d[i] = eqHigh.process (c, eqMid.process (c, eqLow.process (c, d[i])));
    }

    if (chans == 2)
    {
        float w = param ("width") / 100.0f;
        float* l = buffer.getWritePointer (0);
        float* r = buffer.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            float mid = 0.5f * (l[i] + r[i]);
            float side = 0.5f * (l[i] - r[i]) * w;
            l[i] = mid + side;
            r[i] = mid - side;
        }
    }

    buffer.applyGain (dbToGain (param ("output")));

    // Brickwall limiter: instant attack, release knob, sample-peak ceiling
    // (no oversampling, so not true-peak; declared in the manual notes).
    const float ceiling = dbToGain (param ("ceiling"));
    const float releaseCoeff = std::exp (-1.0f / (0.001f * param ("release")
                                                   * (float) hostRate));
    for (int i = 0; i < n; ++i)
    {
        float peak = 0.0f;
        for (int ch = 0; ch < chans; ++ch)
            peak = juce::jmax (peak, std::abs (buffer.getSample (ch, i)));
        float target = peak > ceiling ? ceiling / peak : 1.0f;
        limiterGain = target < limiterGain
                          ? target
                          : target + releaseCoeff * (limiterGain - target);
        for (int ch = 0; ch < chans; ++ch)
        {
            float v = buffer.getSample (ch, i) * limiterGain;
            buffer.setSample (ch, i, juce::jlimit (-ceiling, ceiling, v));
        }
    }
}

void InnocenziNeuralConsoleProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("modelPath0", slots[0].path, nullptr);
    state.setProperty ("modelPath1", slots[1].path, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void InnocenziNeuralConsoleProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        apvts.replaceState (state);
        for (int s = 0; s < 2; ++s)
        {
            auto path = state.getProperty ("modelPath" + juce::String (s)).toString();
            if (path.isNotEmpty())
            {
                juce::String error;
                loadModel (s, juce::File (path), error); // silent if file moved
            }
        }
    }
}

juce::AudioProcessorEditor* InnocenziNeuralConsoleProcessor::createEditor()
{
    return new InnocenziNeuralConsoleEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new InnocenziNeuralConsoleProcessor();
}

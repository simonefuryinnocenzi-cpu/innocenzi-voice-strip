#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

static float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
static float gainToDb (float g) { return 20.0f * std::log10 (juce::jmax (g, 1.0e-6f)); }
static float coeffForMs (float ms, double sr)
{
    return std::exp (-1.0f / juce::jmax (1.0f, ms * 0.001f * (float) sr));
}

//==============================================================================
void InnocenziVoiceStripAudioProcessor::Biquad::setHighPass (double sr, float freq, float q)
{
    float w = juce::MathConstants<float>::twoPi * freq / (float) sr;
    float alpha = std::sin (w) / (2.0f * q), cw = std::cos (w), a0 = 1.0f + alpha;
    b0 = (1.0f + cw) * 0.5f / a0; b1 = -(1.0f + cw) / a0; b2 = b0;
    a1 = -2.0f * cw / a0; a2 = (1.0f - alpha) / a0;
}
void InnocenziVoiceStripAudioProcessor::Biquad::setLowShelf (double sr, float freq, float gainDb)
{
    // Broad, gentle shelf in the spirit of a 1073 low band
    float A = std::pow (10.0f, gainDb / 40.0f);
    float w = juce::MathConstants<float>::twoPi * freq / (float) sr;
    float alpha = std::sin (w) / 2.0f * std::sqrt (2.0f), cw = std::cos (w);
    float sq = 2.0f * std::sqrt (A) * alpha, a0 = (A + 1) + (A - 1) * cw + sq;
    b0 = A * ((A + 1) - (A - 1) * cw + sq) / a0;
    b1 = 2.0f * A * ((A - 1) - (A + 1) * cw) / a0;
    b2 = A * ((A + 1) - (A - 1) * cw - sq) / a0;
    a1 = -2.0f * ((A - 1) + (A + 1) * cw) / a0;
    a2 = ((A + 1) + (A - 1) * cw - sq) / a0;
}
void InnocenziVoiceStripAudioProcessor::Biquad::setHighShelf (double sr, float freq, float gainDb)
{
    float A = std::pow (10.0f, gainDb / 40.0f);
    float w = juce::MathConstants<float>::twoPi * freq / (float) sr;
    float alpha = std::sin (w) / 2.0f * std::sqrt (2.0f), cw = std::cos (w);
    float sq = 2.0f * std::sqrt (A) * alpha, a0 = (A + 1) - (A - 1) * cw + sq;
    b0 = A * ((A + 1) + (A - 1) * cw + sq) / a0;
    b1 = -2.0f * A * ((A - 1) + (A + 1) * cw) / a0;
    b2 = A * ((A + 1) + (A - 1) * cw - sq) / a0;
    a1 = 2.0f * ((A - 1) - (A + 1) * cw) / a0;
    a2 = ((A + 1) - (A - 1) * cw - sq) / a0;
}
void InnocenziVoiceStripAudioProcessor::Biquad::setPeak (double sr, float freq, float q, float gainDb)
{
    float A = std::pow (10.0f, gainDb / 40.0f);
    float w = juce::MathConstants<float>::twoPi * freq / (float) sr;
    float alpha = std::sin (w) / (2.0f * q), cw = std::cos (w), a0 = 1.0f + alpha / A;
    b0 = (1.0f + alpha * A) / a0; b1 = -2.0f * cw / a0; b2 = (1.0f - alpha * A) / a0;
    a1 = b1; a2 = (1.0f - alpha / A) / a0;
}
void InnocenziVoiceStripAudioProcessor::Biquad::setBandPass (double sr, float freq, float q)
{
    float w = juce::MathConstants<float>::twoPi * freq / (float) sr;
    float alpha = std::sin (w) / (2.0f * q), cw = std::cos (w), a0 = 1.0f + alpha;
    b0 = alpha / a0; b1 = 0.0f; b2 = -alpha / a0;
    a1 = -2.0f * cw / a0; a2 = (1.0f - alpha) / a0;
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
InnocenziVoiceStripAudioProcessor::createLayout()
{
    using P = juce::AudioParameterFloat;
    using C = juce::AudioParameterChoice;
    using R = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto add = [&layout] (const char* id, const char* name, R range, float def)
    {
        layout.add (std::make_unique<P> (juce::ParameterID { id, 1 }, name, range, def));
    };

    // Neve-style EQ section (with input, HPF and preamp drive)
    add ("input",    "Input dB",       R (-24, 24, 0.1f), 0);
    add ("hpf",      "High Pass Hz",   R (20, 300, 1.0f, 0.4f), 80);
    add ("lowFreq",  "Low Freq Hz",    R (35, 300, 1.0f, 0.4f), 110);
    add ("low",      "Low dB",         R (-15, 15, 0.1f), 0);
    add ("midFreq",  "Mid Freq Hz",    R (300, 8000, 1.0f, 0.35f), 1600);
    add ("mid",      "Mid dB",         R (-15, 15, 0.1f), 0);
    add ("high",     "High 12k dB",    R (-15, 15, 0.1f), 2);
    add ("drive",    "Preamp Drive",   R (0, 100, 0.1f), 20);

    // 1176-style FET compressor: fixed threshold, drive it with Input
    add ("fetIn",    "1176 Input dB",  R (-24, 24, 0.1f), 0);
    add ("fetAtt",   "1176 Attack ms", R (0.02f, 0.8f, 0.01f, 0.35f), 0.2f);
    add ("fetRel",   "1176 Release ms",R (50, 1100, 1.0f, 0.4f), 200);
    layout.add (std::make_unique<C> (juce::ParameterID { "fetRatio", 1 }, "1176 Ratio",
        juce::StringArray { "4:1", "8:1", "12:1", "20:1", "ALL" }, 0));
    add ("fetOut",   "1176 Output dB", R (-24, 24, 0.1f), 0);

    // LA-2A-style opto compressor
    add ("laPeak",   "LA-2A Peak Reduction", R (0, 100, 0.1f), 40);
    add ("laGain",   "LA-2A Gain dB",       R (0, 40, 0.1f), 10);
    layout.add (std::make_unique<C> (juce::ParameterID { "laMode", 1 }, "LA-2A Mode",
        juce::StringArray { "Compress", "Limit" }, 0));

    // De-esser
    add ("deess",    "De-Esser Amount", R (0, 100, 0.1f), 40);
    add ("deessFreq","De-Esser Freq Hz",R (4000, 10000, 10.0f, 0.5f), 6500);
    add ("deessRange","De-Esser Range dB", R (0, 18, 0.1f), 8);

    // Saturator (tape/tube colour before the limiter)
    add ("satDrive", "Saturator Drive", R (0, 100, 0.1f), 25);
    add ("satTone",  "Saturator Tone",  R (-100, 100, 0.1f), 0);
    add ("satMix",   "Saturator Mix",   R (0, 100, 0.1f), 100);

    // Limiter
    add ("limIn",    "Limiter Input dB", R (-12, 24, 0.1f), 0);
    add ("ceiling",  "Ceiling dB",       R (-12, 0, 0.1f), -0.3f);
    add ("limRel",   "Limiter Release ms", R (10, 500, 1.0f, 0.4f), 80);
    return layout;
}

InnocenziVoiceStripAudioProcessor::InnocenziVoiceStripAudioProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createLayout())
{
}

bool InnocenziVoiceStripAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto in = layouts.getMainInputChannelSet();
    auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void InnocenziVoiceStripAudioProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    for (auto& ch : filters) for (auto& f : ch) f.reset();
    env1176 = envLaFast = envLaSlow = deessEnv = 0.0f;
    gain1176 = gainLa = limiterGain = 1.0f;
}

void InnocenziVoiceStripAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                       juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    if (numCh == 0) return;
    for (int ch = numCh; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    for (int ch = 0; ch < 2; ++ch)
    {
        filters[ch][0].setHighPass  (sampleRate, param ("hpf"), 0.707f);
        filters[ch][1].setLowShelf  (sampleRate, param ("lowFreq"), param ("low"));
        // Wide, musical mid bell like a 1073 presence band
        filters[ch][2].setPeak      (sampleRate, param ("midFreq"), 0.7f, param ("mid"));
        filters[ch][3].setHighShelf (sampleRate, 12000.0f, param ("high"));
        filters[ch][4].setBandPass  (sampleRate, param ("deessFreq"), 1.1f);
    }

    const float inGain    = dbToGain (param ("input"));
    const float drive     = param ("drive") / 100.0f;
    const float driveGain = 1.0f + drive * 7.0f;

    // 1176
    const float fetInGain = dbToGain (param ("fetIn"));
    const float fetOutGain = dbToGain (param ("fetOut"));
    const float fetAttC = coeffForMs (param ("fetAtt"), sampleRate);
    const float fetRelC = coeffForMs (param ("fetRel"), sampleRate);
    const int ratioIdx = (int) param ("fetRatio");
    const bool allButtons = ratioIdx == 4;
    const float fetRatio = ratioIdx == 0 ? 4.0f : ratioIdx == 1 ? 8.0f
                         : ratioIdx == 2 ? 12.0f : ratioIdx == 3 ? 20.0f : 12.0f;
    const float fetThrDb = allButtons ? -24.0f : -18.0f;

    // LA-2A: peak reduction lowers the threshold; opto cell = slow, program-dependent
    const float laPeak = param ("laPeak") / 100.0f;
    const float laThrDb = -6.0f - laPeak * 30.0f;
    const float laRatio = (int) param ("laMode") == 1 ? 10.0f : 3.0f;
    const float laGainMakeup = dbToGain (param ("laGain") - 10.0f);
    const float laAttC = coeffForMs (10.0f, sampleRate);
    const float laRelFastC = coeffForMs (60.0f, sampleRate);
    const float laRelSlowC = coeffForMs (1500.0f, sampleRate);

    // De-esser
    const float deessAmt = param ("deess") / 100.0f;
    const float deessRange = param ("deessRange");

    // Saturator (tape/tube colour before the limiter)
    add ("satDrive", "Saturator Drive", R (0, 100, 0.1f), 25);
    add ("satTone",  "Saturator Tone",  R (-100, 100, 0.1f), 0);
    add ("satMix",   "Saturator Mix",   R (0, 100, 0.1f), 100);

    // Saturator
    const float satAmt = param ("satDrive") / 100.0f;
    const float satGain = 1.0f + satAmt * 9.0f;
    const float satMix = param ("satMix") / 100.0f;
    const float satTone = param ("satTone") / 100.0f; // -1 dark .. +1 bright
    const float satLpCoeff = coeffForMs (satTone < 0 ? 0.02f - satTone * 0.10f : 0.02f, sampleRate);

    // Limiter
    const float limInGain = dbToGain (param ("limIn"));
    const float ceiling = dbToGain (param ("ceiling"));
    const float limRelC = coeffForMs (param ("limRel"), sampleRate);

    float minFet = 1.0f, minLa = 1.0f, minLim = 1.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float x[2] = { 0.0f, 0.0f };
        for (int ch = 0; ch < numCh; ++ch)
            x[ch] = buffer.getSample (ch, i) * inGain;
        if (numCh == 1) x[1] = x[0];

        // Neve EQ + preamp colour
        for (int ch = 0; ch < 2; ++ch)
        {
            float s = x[ch];
            for (int f = 0; f < 4; ++f) s = filters[ch][f].process (s);
            float sat = std::tanh (s * driveGain) / std::tanh (driveGain * 0.65f + 0.35f);
            x[ch] = s * (1.0f - drive * 0.65f) + sat * drive * 0.65f;
            x[ch] *= fetInGain;
        }

        // ---- 1176 FET ----
        float level = juce::jmax (std::abs (x[0]), std::abs (x[1]));
        float c = level > env1176 ? fetAttC : fetRelC;
        env1176 = c * env1176 + (1 - c) * level;
        float overDb = gainToDb (env1176) - fetThrDb;
        float fetTarget = overDb > 0.0f
            ? dbToGain (-overDb * (1.0f - 1.0f / fetRatio)) : 1.0f;
        float gc = fetTarget < gain1176 ? fetAttC : fetRelC;
        gain1176 = gc * gain1176 + (1 - gc) * fetTarget;
        minFet = juce::jmin (minFet, gain1176);
        for (int ch = 0; ch < 2; ++ch)
        {
            float s = x[ch] * gain1176;
            if (allButtons) // extra grit when slamming it
                s = std::tanh (s * 1.6f) * 0.85f;
            x[ch] = s * fetOutGain;
        }

        // ---- LA-2A opto ----
        level = juce::jmax (std::abs (x[0]), std::abs (x[1]));
        if (level > envLaFast)
        {
            envLaFast = laAttC * envLaFast + (1 - laAttC) * level;
            envLaSlow = laAttC * envLaSlow + (1 - laAttC) * level;
        }
        else
        {
            envLaFast = laRelFastC * envLaFast + (1 - laRelFastC) * level;
            envLaSlow = laRelSlowC * envLaSlow + (1 - laRelSlowC) * level;
        }
        // T4 cell: mostly fast release with a slow tail that remembers loud passages
        float laEnv = juce::jmax (envLaFast, envLaSlow * 0.85f);
        float laOver = gainToDb (laEnv) - laThrDb;
        float laTarget = 1.0f;
        if (laOver > -6.0f) // soft knee
        {
            float knee = juce::jlimit (0.0f, 1.0f, (laOver + 6.0f) / 12.0f);
            laTarget = dbToGain (-juce::jmax (0.0f, laOver)
                                 * (1.0f - 1.0f / laRatio) * knee);
        }
        float laGc = coeffForMs (laTarget < gainLa ? 10.0f : 120.0f, sampleRate);
        gainLa = laGc * gainLa + (1 - laGc) * laTarget;
        minLa = juce::jmin (minLa, gainLa);
        for (int ch = 0; ch < 2; ++ch) x[ch] *= gainLa * laGainMakeup;

        // ---- De-esser ----
        float band[2], bandMono = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
        {
            band[ch] = filters[ch][4].process (x[ch]);
            bandMono = juce::jmax (bandMono, std::abs (band[ch]));
        }
        float dC = coeffForMs (bandMono > deessEnv ? 1.0f : 50.0f, sampleRate);
        deessEnv = dC * deessEnv + (1 - dC) * bandMono;
        float deessThrDb = -34.0f + (1.0f - deessAmt) * 22.0f;
        float excess = juce::jmax (0.0f, gainToDb (deessEnv) - deessThrDb);
        float reductionDb = juce::jmin (deessRange, excess * deessAmt);
        float subtract = juce::jlimit (0.0f, 0.9f, 1.0f - dbToGain (-reductionDb));
        for (int ch = 0; ch < 2; ++ch) x[ch] -= band[ch] * subtract;

        // ---- Saturator: asymmetric soft clip, even harmonics, tone tilt ----
        for (int ch = 0; ch < 2; ++ch)
        {
            float dry = x[ch];
            float driven = dry * satGain;
            float wet = std::tanh (driven + 0.18f * driven * std::abs (driven))
                        / std::tanh (satGain * 0.7f + 0.3f) * 0.8f;
            satLp[ch] = satLpCoeff * satLp[ch] + (1.0f - satLpCoeff) * wet;
            float toned = satTone < 0 ? satLp[ch]
                                      : wet + satTone * 0.5f * (wet - satLp[ch]);
            x[ch] = dry * (1.0f - satMix) + toned * satMix;
        }

        // ---- Limiter ----
        for (int ch = 0; ch < 2; ++ch) x[ch] *= limInGain;
        level = juce::jmax (std::abs (x[0]), std::abs (x[1]));
        float limTarget = level > ceiling ? ceiling / level : 1.0f;
        if (limTarget < limiterGain)
            limiterGain = limTarget; // instant attack: no overshoot
        else
            limiterGain = limRelC * limiterGain + (1 - limRelC) * limTarget;
        minLim = juce::jmin (minLim, limiterGain);

        float outPeak = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
        {
            float out = x[ch] * limiterGain;
            buffer.setSample (ch, i, out);
            outPeak = juce::jmax (outPeak, std::abs (out));
        }
        float vuC = coeffForMs (outPeak > vuEnv ? 8.0f : 180.0f, sampleRate);
        vuEnv = vuC * vuEnv + (1.0f - vuC) * outPeak;
    }

    gr1176Db.store (gainToDb (minFet));
    grLa2aDb.store (gainToDb (minLa));
    grLimiterDb.store (gainToDb (minLim));
    outputDb.store (gainToDb (juce::jmax (vuEnv, 0.00001f)));
}

juce::AudioProcessorEditor* InnocenziVoiceStripAudioProcessor::createEditor()
{
    return new InnocenziVoiceStripAudioProcessorEditor (*this);
}

void InnocenziVoiceStripAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void InnocenziVoiceStripAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new InnocenziVoiceStripAudioProcessor();
}

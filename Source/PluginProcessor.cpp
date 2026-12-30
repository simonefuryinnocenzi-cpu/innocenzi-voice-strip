#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

static float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
static float gainToDb (float g) { return 20.0f * std::log10 (juce::jmax (g, 1.0e-6f)); }
// Asymmetric soft clipper: bias shifts the curve so even harmonics (2nd, 4th)
// appear alongside odd ones, like a single-ended class-A / tube stage.
// bias = 0 gives a symmetric curve (odd harmonics only, push-pull / FET-ish).
static float asymTanh (float x, float drive, float bias)
{
    float norm = std::tanh (drive * (1.0f + bias)) - std::tanh (drive * bias);
    if (norm < 0.001f) norm = 0.001f;
    return (std::tanh (drive * (x + bias)) - std::tanh (drive * bias)) / norm;
}

// First-order ADAA (antiderivative antialiasing) for the asymmetric tanh:
// F(x) = log(cosh(k(x+bias)))/k is the antiderivative of tanh(k(x+bias)),
// so (F(x)-F(xPrev))/(x-xPrev) is the exact average of the curve over the
// sample interval. Combined with 4x oversampling this pushes aliasing
// products far below audibility. logCosh is evaluated stably.
static float logCosh (float z)
{
    float a = std::abs (z);
    return a + std::log1p (std::exp (-2.0f * a)) - 0.6931471805599453f;
}
static float asymTanhAdaa (float x, float drive, float bias, float& prevX)
{
    float norm = std::tanh (drive * (1.0f + bias)) - std::tanh (drive * bias);
    if (norm < 0.001f) norm = 0.001f;
    float dx = x - prevX;
    float y;
    if (std::abs (dx) < 1.0e-5f || drive < 1.0e-4f)
        y = std::tanh (drive * (x + bias));
    else
        y = (logCosh (drive * (x + bias)) - logCosh (drive * (prevX + bias)))
            / (drive * dx);
    prevX = x;
    return (y - std::tanh (drive * bias)) / norm;
}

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
    // Universal Audio Solo/610 tube preamp (before the EQ)
    add ("soloGain",  "Solo/610 Gain",      R (0, 100, 0.1f), 35);
    add ("soloLevel", "Solo/610 Level dB",  R (-24, 12, 0.1f), 0);
    add ("soloZ",     "Solo/610 Impedance", R (0, 100, 0.1f), 50);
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

    // Saturator
    add ("satDrive", "Saturator Drive", R (0, 100, 0.1f), 12);
    add ("satTone",  "Saturator Tone",  R (-100, 100, 0.1f), 0);
    add ("satMix",   "Saturator Mix",   R (0, 100, 0.1f), 70);

    // Limiter
    add ("limIn",    "Limiter Input dB", R (-12, 24, 0.1f), 0);
    add ("ceiling",  "Ceiling dB",       R (-12, 0, 0.1f), -0.3f);
    add ("limRel",   "Limiter Release ms", R (10, 500, 1.0f, 0.4f), 80);
    // Section IN switches (bypass): on = section in the chain
    for (int i = 0; i < 7; ++i)
        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { "in" + juce::String (i), 1 },
            "IN " + juce::String (i + 1), true));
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

void InnocenziVoiceStripAudioProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    baseSampleRate = sr;
    sampleRate = sr * 4.0;
    preparedBlockSize = juce::jmax (1, samplesPerBlock);
    oversampler.initProcessing ((size_t) preparedBlockSize);
    oversampler.reset();
    setLatencySamples (juce::roundToInt (oversampler.getLatencyInSamples()));
    monoScratch.setSize (2, preparedBlockSize);
    for (auto& ch : adaaPrev) for (auto& v : ch) v = 0.0f;
    for (auto& ch : filters) for (auto& f : ch) f.reset();
    env1176 = envLaFast = envLaSlow = deessEnv = 0.0f;
    gain1176 = gainLa = limiterGain = 1.0f;
}

void InnocenziVoiceStripAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                       juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (numSamples > preparedBlockSize)
    {
        preparedBlockSize = numSamples;
        oversampler.initProcessing ((size_t) preparedBlockSize);
        oversampler.reset();
    }
    if (buffer.getNumChannels() >= 2)
    {
        auto osBlock = oversampler.processSamplesUp (juce::dsp::AudioBlock<float> (buffer));
        float* ptrs[2] = { osBlock.getChannelPointer (0), osBlock.getChannelPointer (1) };
        juce::AudioBuffer<float> osBuffer (ptrs, 2, (int) osBlock.getNumSamples());
        processChain (osBuffer);
        auto outBlock = juce::dsp::AudioBlock<float> (buffer);
        oversampler.processSamplesDown (outBlock);
    }
    else if (buffer.getNumChannels() == 1)
    {
        if (monoScratch.getNumSamples() < numSamples)
            monoScratch.setSize (2, numSamples, false, false, true);
        monoScratch.copyFrom (0, 0, buffer, 0, 0, numSamples);
        monoScratch.copyFrom (1, 0, buffer, 0, 0, numSamples);
        juce::AudioBuffer<float> stereoView (monoScratch.getArrayOfWritePointers(), 2, numSamples);
        auto osBlock = oversampler.processSamplesUp (juce::dsp::AudioBlock<float> (stereoView));
        float* ptrs[2] = { osBlock.getChannelPointer (0), osBlock.getChannelPointer (1) };
        juce::AudioBuffer<float> osBuffer (ptrs, 2, (int) osBlock.getNumSamples());
        processChain (osBuffer);
        auto outBlock = juce::dsp::AudioBlock<float> (stereoView);
        oversampler.processSamplesDown (outBlock);
        buffer.copyFrom (0, 0, monoScratch, 0, 0, numSamples);
    }
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);
}

void InnocenziVoiceStripAudioProcessor::processChain (juce::AudioBuffer<float>& buffer)
{
    sampleRate = baseSampleRate * 4.0;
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

        // ---- Universal Audio Solo/610 tube preamp ----
        // 12AX7 + 12AT7 all-tube path with input transformer: Gain pushes
        // the first tube stage (even-harmonic warmth, soft breakup when
        // cranked), Level is the output attenuator, Impedance loads the
        // source: low Z darkens and thickens, high Z opens the top end.
        if (param ("in0") > 0.5f)
        {
            float gAmt = param ("soloGain") / 100.0f;
            float zAmt = param ("soloZ") / 100.0f;
            float tubeK = 0.45f + gAmt * 2.6f;
            float preGain = 0.55f + gAmt * 1.9f;
            float outGain = dbToGain (param ("soloLevel")) * (1.15f - gAmt * 0.45f);
            float lpC = coeffForMs (0.006f + (1.0f - zAmt) * 0.030f, sampleRate);
            for (int ch = 0; ch < 2; ++ch)
            {
                float s = x[ch] * preGain;
                // 610 input transformer: LF core saturation before the tubes
                float txC = coeffForMs (0.65f, sampleRate);
                soloTxLf[ch] = txC * soloTxLf[ch] + (1.0f - txC) * s;
                float txHf = s - soloTxLf[ch];
                s = asymTanhAdaa (soloTxLf[ch] * (1.0f + gAmt * 1.2f),
                                  0.5f + gAmt * 1.4f, 0.08f, adaaPrev[ch][9]) * 0.94f
                  + asymTanhAdaa (txHf, 0.4f + gAmt * 0.8f, 0.04f, adaaPrev[ch][10]);
                // first triode: gentle asymmetric warmth
                s = asymTanhAdaa (s, tubeK, 0.13f, adaaPrev[ch][0]);
                // second stage (12AT7 driver): firmer, a touch more odd
                s = asymTanhAdaa (s, 0.5f + gAmt * 1.1f, 0.05f, adaaPrev[ch][1]);
                // impedance loading: low-pass whose corner follows Z
                soloLp[ch] = lpC * soloLp[ch] + (1.0f - lpC) * s;
                float loaded = s * (0.55f + zAmt * 0.45f)
                             + soloLp[ch] * (0.45f - zAmt * 0.45f);
                x[ch] = loaded * outGain;
            }
        }

        // Neve EQ + preamp colour
        if (param ("in1") > 0.5f) for (int ch = 0; ch < 2; ++ch)
        {
            float s = x[ch];
            for (int f = 0; f < 4; ++f) s = filters[ch][f].process (s);
            // Neve 1073 colour: input transformer + BA283 class-A stage.
            // Predominantly 2nd harmonic with 3rd rising as you push it, and
            // the transformer saturates low frequencies first (core flux),
            // so the LF band is driven harder than the rest.
            float lfCoeff = coeffForMs (0.65f, sampleRate); // ~245 Hz split
            neveLf[ch] = lfCoeff * neveLf[ch] + (1.0f - lfCoeff) * s;
            float hf = s - neveLf[ch];
            float k = 0.6f + drive * 3.2f;                  // Drive knob = preamp push
            float bias = 0.10f + drive * 0.10f;             // class-A asymmetry -> 2nd harmonic
            float lfSat = asymTanhAdaa (neveLf[ch] * (1.0f + drive * 1.6f), k * 1.35f, bias, adaaPrev[ch][2]);
            float hfSat = asymTanhAdaa (hf, k, bias * 0.7f, adaaPrev[ch][3]);
            // BA283 second class-A stage: gentle extra even harmonics
            hfSat = asymTanhAdaa (hfSat, 0.35f + drive * 0.8f, 0.06f, adaaPrev[ch][7]);
            float coloured = lfSat * 0.92f + hfSat;
            float mixAmt = 0.25f + drive * 0.65f;           // always a little iron in the path
            x[ch] = s * (1.0f - mixAmt) + coloured * mixAmt;
        }

        for (int ch = 0; ch < 2; ++ch) x[ch] *= fetInGain;
        // ---- 1176 FET ----
        float level = 0.0f;
        if (param ("in2") > 0.5f) {
        level = juce::jmax (std::abs (x[0]), std::abs (x[1]));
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
            // 1176 colour: the FET gain cell distorts more the harder it
            // works (distortion tracks gain reduction and fast attacks),
            // mostly odd harmonics with a little 2nd from the output
            // transformer. ALL-buttons pushes the bias off and grits up.
            float grDbNow = -gainToDb (gain1176);
            float fetAmt = juce::jlimit (0.0f, 1.0f, grDbNow / 14.0f);
            float fetDrive = 0.35f + fetAmt * 1.5f + (allButtons ? 0.9f : 0.0f);
            float fetBias = allButtons ? 0.16f : 0.045f;
            float fetSat = asymTanhAdaa (s, fetDrive, fetBias, adaaPrev[ch][4]);
            float fetMix = 0.18f + fetAmt * 0.55f + (allButtons ? 0.25f : 0.0f);
            s = s * (1.0f - fetMix) + fetSat * fetMix;
            // 1176 output transformer: LF saturation, HF stays open
            float txC = coeffForMs (0.65f, sampleRate);
            fetTxLf[ch] = txC * fetTxLf[ch] + (1.0f - txC) * s;
            float txHf = s - fetTxLf[ch];
            s = asymTanhAdaa (fetTxLf[ch] * (1.0f + fetAmt * 1.1f),
                              0.55f + fetAmt * 1.3f, 0.06f, adaaPrev[ch][11]) * 0.94f
              + txHf;
            x[ch] = s * fetOutGain;
        }

        }
        // ---- LA-2A opto ----
        if (param ("in3") > 0.5f) {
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
        for (int ch = 0; ch < 2; ++ch)
        {
            float s = x[ch] * gainLa * laGainMakeup;
            // Teletronix LA-2A colour: 12AX7 input + 6AQ5 output tube
            // makeup stage. Warm even-harmonic glow that grows with level,
            // gentle HF softening, very soft knee into saturation.
            float tubeDrive = 0.55f + laPeak * 0.9f
                            + juce::jlimit (0.0f, 0.6f, (param ("laGain") - 10.0f) * 0.03f);
            float tubeSat = asymTanhAdaa (s, tubeDrive, 0.11f, adaaPrev[ch][5]);
            // 6AQ5 output tube after the 12AX7: second warm stage
            tubeSat = asymTanhAdaa (tubeSat, 0.4f + laPeak * 0.5f, 0.07f, adaaPrev[ch][6]);
            float tubeMix = 0.30f + laPeak * 0.35f;
            s = s * (1.0f - tubeMix) + tubeSat * tubeMix;
            float lpC = coeffForMs (0.012f, sampleRate); // soft top end
            laTubeLp[ch] = lpC * laTubeLp[ch] + (1.0f - lpC) * s;
            x[ch] = s * 0.82f + laTubeLp[ch] * 0.18f;
        }

        }
        // ---- De-esser ----
        if (param ("in4") > 0.5f) {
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
        for (int ch = 0; ch < 2; ++ch)
        {
            x[ch] -= band[ch] * subtract;
            // de-esser VCA colour: faint even harmonics tracking reduction
            float vca = asymTanhAdaa (x[ch], 0.3f + subtract * 0.9f, 0.05f, adaaPrev[ch][12]);
            x[ch] = x[ch] * (1.0f - subtract * 0.35f) + vca * subtract * 0.35f;
        }

        }
        // ---- Saturator: asymmetric soft clip, even harmonics, tone tilt ----
        if (param ("in5") > 0.5f) for (int ch = 0; ch < 2; ++ch)
        {
            float dry = x[ch];
            float driven = dry * satGain;
            float shaped = driven + 0.18f * driven * std::abs (driven);
            float wet = asymTanhAdaa (shaped, 1.0f, 0.0f, adaaPrev[ch][8])
                        * (std::tanh (1.0f) ) / std::tanh (satGain * 0.7f + 0.3f) * 0.8f;
            // second saturation stage (output tube/transformer of the box)
            wet = asymTanhAdaa (wet, 0.4f + satAmt * 1.0f, 0.06f, adaaPrev[ch][13]);
            satLp[ch] = satLpCoeff * satLp[ch] + (1.0f - satLpCoeff) * wet;
            float toned = satTone < 0 ? satLp[ch]
                                      : wet + satTone * 0.5f * (wet - satLp[ch]);
            x[ch] = dry * (1.0f - satMix) + toned * satMix;
        }

        // ---- Limiter ----
        if (param ("in6") > 0.5f) {
        for (int ch = 0; ch < 2; ++ch) x[ch] *= limInGain;
        level = juce::jmax (std::abs (x[0]), std::abs (x[1]));
        float limTarget = level > ceiling ? ceiling / level : 1.0f;
        if (limTarget < limiterGain)
            limiterGain = limTarget; // instant attack: no overshoot
        else
            limiterGain = limRelC * limiterGain + (1 - limRelC) * limTarget;
        minLim = juce::jmin (minLim, limiterGain);
        } else limiterGain = 1.0f;

        float outPeak = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
        {
            float out = x[ch] * limiterGain;
            if (param ("in6") > 0.5f)
            {
                // analogue ceiling: soft saturation just above ceiling so
                // intersample peaks (visible at 4x) are shaved, not squared
                float ceilSoft = ceiling * 1.15f;
                out = ceilSoft * std::tanh (out / ceilSoft);
            }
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

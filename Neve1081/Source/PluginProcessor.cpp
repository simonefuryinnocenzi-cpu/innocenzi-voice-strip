#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

namespace
{
float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }
float gainToDb (float g) { return 20.0f * std::log10 (juce::jmax (g, 1.0e-7f)); }
float coeffForMs (float ms, double sr)
{ return std::exp (-1.0f / (0.001f * ms * (float) sr)); }

// Asymmetric tanh: bias term generates even harmonics (2nd), the tanh
// core generates odd harmonics (3rd, 5th). Normalised to unity at small
// signal so levels stay honest.
float asymTanh (float x, float k, float bias)
{
    float norm = std::tanh (k * (1.0f + bias)) - std::tanh (k * bias);
    return (std::tanh (k * (x + bias)) - std::tanh (k * bias))
           / juce::jmax (norm, 1.0e-6f);
}
// Push-pull pair (BA340: BC441/BC461 complementary): symmetric transfer
// with a soft crossover notch -> predominantly odd harmonics that grow
// at low level, the class A/B signature.
// First-order ADAA for the asymmetric tanh (see Voice Strip): exact
// average of the curve over the sample interval via its antiderivative
// log(cosh(k(x+bias)))/k, on top of 4x oversampling.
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
float pushPull (float x, float k, float crossover, float& prevX)
{
    float dead = crossover * std::tanh (x / juce::jmax (crossover, 1.0e-5f));
    float y = x - dead * 0.35f;
    return asymTanhAdaa (y, k, 0.012f, prevX); // slight device mismatch -> a little 2nd
}
void setPeaking (Innocenzi1081Processor::Biquad& b, double sr, float freq, float q, float gainDb);
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout
Innocenzi1081Processor::createLayout()
{
    using P = juce::AudioParameterFloat;
    using C = juce::AudioParameterChoice;
    using B = juce::AudioParameterBool;
    using R = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto add = [&layout] (const char* id, const char* name, R range, float def)
    { layout.add (std::make_unique<P> (juce::ParameterID { id, 1 }, name, range, def)); };
    auto choice = [&layout] (const char* id, const char* name, juce::StringArray opts, int def)
    { layout.add (std::make_unique<C> (juce::ParameterID { id, 1 }, name, opts, def)); };

    // Preamp: stepped gain like the Elma switch (5 dB steps, mic +20..+80)
    add ("gain", "Gain dB", R (0, 60, 5.0f), 20);
    choice ("impedance", "Impedance", { "300 Ohm", "1200 Ohm" }, 1);
    layout.add (std::make_unique<B> (juce::ParameterID { "phantom", 1 }, "Phantom +48V", false));
    add ("output", "Output dB", R (-24, 12, 0.1f), 0);

    // EQ: switched frequencies exactly as the 1081 manual
    choice ("highFreq", "High Freq", { "3.3k", "4.7k", "6.8k", "10k", "15k", "OFF" }, 3);
    add ("highGain", "High Gain dB", R (-18, 18, 0.1f), 0);
    choice ("hmFreq", "High-Mid Freq",
            { "1.5k","1.8k","2.2k","2.7k","3.3k","3.9k","4.7k","5.6k","6.8k","8.2k","OFF" }, 5);
    add ("hmGain", "High-Mid Gain dB", R (-18, 18, 0.1f), 0);
    layout.add (std::make_unique<B> (juce::ParameterID { "hmHiQ", 1 }, "High-Mid Hi-Q", false));
    choice ("lmFreq", "Low-Mid Freq",
            { "220","270","330","390","470","560","680","820","1000","1200","OFF" }, 4);
    add ("lmGain", "Low-Mid Gain dB", R (-18, 18, 0.1f), 0);
    layout.add (std::make_unique<B> (juce::ParameterID { "lmHiQ", 1 }, "Low-Mid Hi-Q", false));
    choice ("lowFreq", "Low Freq", { "33","56","100","180","330","OFF" }, 2);
    add ("lowGain", "Low Gain dB", R (-18, 18, 0.1f), 0);
    choice ("hpFreq", "High-Pass", { "27","47","82","150","270","OFF" }, 5);
    choice ("lpFreq", "Low-Pass", { "3.9k","5.6k","8.2k","12k","18k","OFF" }, 5);
    layout.add (std::make_unique<B> (juce::ParameterID { "eqIn", 1 }, "EQ IN", true));
    return layout;
}

Innocenzi1081Processor::Innocenzi1081Processor()
    : AudioProcessor (BusesProperties()
          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Innocenzi1081", createLayout())
{
}

void Innocenzi1081Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    baseSampleRate = sampleRate;
    sr = sampleRate * 4.0;
    preparedBlockSize = juce::jmax (1, samplesPerBlock);
    oversampler.initProcessing ((size_t) preparedBlockSize);
    oversampler.reset();
    setLatencySamples (juce::roundToInt (oversampler.getLatencyInSamples()));
    monoScratch.setSize (2, preparedBlockSize);
    for (auto& ch : adaaPrev) for (auto& v : ch) v = 0.0f;
    for (auto& ch : filt) for (auto& f : ch) f = Biquad();
    inTxLf[0]=inTxLf[1]=outTxLf[0]=outTxLf[1]=hfSoft[0]=hfSoft[1]=0.0f;
}

bool Innocenzi1081Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto in = layouts.getMainInputChannelSet();
    auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
           && out == in;
}

namespace
{
void coeffs (Innocenzi1081Processor::Biquad& b, double sr, float freq, float q,
             float gainDb, int type) // 0 peak, 1 lowShelf, 2 highShelf, 3 hp, 4 lp
{
    float w = 2.0f * juce::MathConstants<float>::pi * freq / (float) sr;
    float alpha = std::sin (w) / (2.0f * q);
    float cw = std::cos (w);
    float A = std::pow (10.0f, gainDb / 40.0f);
    float b0=1,b1=0,b2=0,a0=1,a1=0,a2=0;
    if (type == 0)
    { b0=1+alpha*A; b1=-2*cw; b2=1-alpha*A; a0=1+alpha/A; a1=-2*cw; a2=1-alpha/A; }
    else if (type == 1)
    { float s=2*std::sqrt(A)*alpha;
      b0=A*((A+1)-(A-1)*cw+s); b1=2*A*((A-1)-(A+1)*cw); b2=A*((A+1)-(A-1)*cw-s);
      a0=(A+1)+(A-1)*cw+s; a1=-2*((A-1)+(A+1)*cw); a2=(A+1)+(A-1)*cw-s; }
    else if (type == 2)
    { float s=2*std::sqrt(A)*alpha;
      b0=A*((A+1)+(A-1)*cw+s); b1=-2*A*((A-1)+(A+1)*cw); b2=A*((A+1)+(A-1)*cw-s);
      a0=(A+1)-(A-1)*cw+s; a1=2*((A-1)-(A+1)*cw); a2=(A+1)-(A-1)*cw-s; }
    else if (type == 3)
    { b0=(1+cw)/2; b1=-(1+cw); b2=(1+cw)/2; a0=1+alpha; a1=-2*cw; a2=1-alpha; }
    else
    { b0=(1-cw)/2; b1=1-cw; b2=(1-cw)/2; a0=1+alpha; a1=-2*cw; a2=1-alpha; }
    b.set (b0/a0, b1/a0, b2/a0, a1/a0, a2/a0);
}
} // namespace

void Innocenzi1081Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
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

void Innocenzi1081Processor::processChain (juce::AudioBuffer<float>& buffer)
{
    sr = baseSampleRate * 4.0;
    const int numSamples = buffer.getNumSamples();
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    if (numCh == 0) return;
    for (int ch = numCh; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    static const float highF[] = {3300,4700,6800,10000,15000,0};
    static const float hmF[] = {1500,1800,2200,2700,3300,3900,4700,5600,6800,8200,0};
    static const float lmF[] = {220,270,330,390,470,560,680,820,1000,1200,0};
    static const float lowF[] = {33,56,100,180,330,0};
    static const float hpF[] = {27,47,82,150,270,0};
    static const float lpF[] = {3900,5600,8200,12000,18000,0};
    const bool eqIn = param ("eqIn") > 0.5f;
    for (int ch = 0; ch < 2; ++ch)
    {
        float f;
        f = hpF[(int) param ("hpFreq")];
        coeffs (filt[ch][0], sr, f > 0 ? f : 10.0f, 0.707f, 0, 3);
        f = lpF[(int) param ("lpFreq")];
        coeffs (filt[ch][1], sr, f > 0 ? f : 19000.0f, 0.707f, 0, 4);
        f = lowF[(int) param ("lowFreq")];
        coeffs (filt[ch][2], sr, f > 0 ? f : 100.0f, 0.7f,
                f > 0 ? param ("lowGain") : 0.0f, 1);
        f = lmF[(int) param ("lmFreq")];
        coeffs (filt[ch][3], sr, f > 0 ? f : 470.0f,
                param ("lmHiQ") > 0.5f ? 2.2f : 0.9f,
                f > 0 ? param ("lmGain") : 0.0f, 0);
        f = hmF[(int) param ("hmFreq")];
        coeffs (filt[ch][4], sr, f > 0 ? f : 3900.0f,
                param ("hmHiQ") > 0.5f ? 2.2f : 0.9f,
                f > 0 ? param ("hmGain") : 0.0f, 0);
        f = highF[(int) param ("highFreq")];
        coeffs (filt[ch][5], sr, f > 0 ? f : 10000.0f, 0.7f,
                f > 0 ? param ("highGain") : 0.0f, 2);
    }

    const float gainDb = param ("gain");            // 0..60 over line level
    const float drive = gainDb / 60.0f;              // how hard BA338 works
    const float preGain = dbToGain (gainDb * 0.55f); // staged: rest after EQ
    const float postGain = dbToGain (gainDb * 0.45f - 18.0f + param ("output"));
    const bool hiZ = param ("impedance") > 0.5f;
    const float txLfC = coeffForMs (0.65f, sr);      // ~245 Hz transformer split

    float peak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        float x[2] = {0,0};
        for (int ch = 0; ch < numCh; ++ch) x[ch] = buffer.getSample (ch, i);
        if (numCh == 1) x[1] = x[0];

        for (int ch = 0; ch < 2; ++ch)
        {
            float s = x[ch];
            // ---- 10468 input transformer (Marinair) ----
            // Core saturates LF first: split ~245 Hz, drive LF harder.
            // Hysteresis-ish asymmetry -> 2nd harmonic, grows with level.
            inTxLf[ch] = txLfC * inTxLf[ch] + (1 - txLfC) * s;
            float hf = s - inTxLf[ch];
            float lfSat = asymTanhAdaa (inTxLf[ch] * (1.0f + drive * 1.8f),
                                    0.55f + drive * 1.6f, 0.09f, adaaPrev[ch][0]);
            float hfSat = asymTanhAdaa (hf, 0.45f + drive * 1.0f, 0.05f, adaaPrev[ch][1]);
            s = lfSat * 0.92f + hfSat;
            // Impedance loading: 300 Ohm loads the mic, darker/thicker;
            // 1200 Ohm opens the top.
            float lpC = coeffForMs (hiZ ? 0.004f : 0.016f, sr);
            hfSoft[ch] = lpC * hfSoft[ch] + (1 - lpC) * s;
            s = hiZ ? s : s * 0.72f + hfSoft[ch] * 0.28f;

            // ---- BA338 preamp card (class A/B discrete) ----
            // Gain pushes the card: even harmonics from asymmetry at
            // moderate drive, odd harmonics take over when cranked,
            // exactly the 1081 behaviour at high gain settings.
            s *= preGain;
            float k = 0.5f + drive * 2.8f;
            float bias = 0.11f - drive * 0.05f;
            s = asymTanhAdaa (s, k, bias, adaaPrev[ch][2]);
            s = pushPull (s, 0.45f + drive * 1.2f, 0.012f + drive * 0.02f, adaaPrev[ch][3]);
            // BA338 emitter-follower output: gentle asymmetric loading
            s = asymTanhAdaa (s, 0.3f + drive * 0.6f, 0.04f, adaaPrev[ch][7]);

            // ---- EQ (still slightly coloured when out, as hardware) ----
            if (eqIn)
            {
                for (int fIdx = 0; fIdx < 6; ++fIdx)
                    s = filt[ch][fIdx].process (s);
                // EQ inductor cores: faint saturation, grows with level
                s = asymTanhAdaa (s, 0.35f + drive * 0.7f, 0.03f, adaaPrev[ch][8]);
            }

            // ---- BA340 output card + LO2567 output transformer ----
            // Push-pull BC441/BC461: crossover notch -> odd harmonics,
            // non-gapped core saturates LF, HF gently softened.
            s *= postGain;
            outTxLf[ch] = txLfC * outTxLf[ch] + (1 - txLfC) * s;
            float ohf = s - outTxLf[ch];
            float olf = asymTanhAdaa (outTxLf[ch] * 1.25f, 0.7f + drive * 1.4f, 0.07f, adaaPrev[ch][4]);
            float ohfSat = pushPull (ohf, 0.55f + drive * 1.1f, 0.015f, adaaPrev[ch][5]);
            // BA340 second push-pull pass: crossover grit at low level
            ohfSat = pushPull (ohfSat, 0.35f + drive * 0.7f, 0.010f, adaaPrev[ch][6]);
            s = olf * 0.94f + ohfSat;
            x[ch] = s;
        }
        for (int ch = 0; ch < numCh; ++ch)
        {
            buffer.setSample (ch, i, x[ch]);
            peak = juce::jmax (peak, std::abs (x[ch]));
        }
    }
    float c = coeffForMs (peak > vuEnv ? 8.0f : 180.0f, sr);
    vuEnv = c * vuEnv + (1 - c) * peak;
    outputDb.store (gainToDb (juce::jmax (vuEnv, 1.0e-5f)));
}

juce::AudioProcessorEditor* Innocenzi1081Processor::createEditor()
{ return new Innocenzi1081Editor (*this); }

void Innocenzi1081Processor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}
void Innocenzi1081Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{ return new Innocenzi1081Processor(); }

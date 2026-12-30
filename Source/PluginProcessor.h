#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>

// Innocenzi Voice Strip
// Neve-style EQ -> 1176-style FET compressor -> LA-2A-style opto compressor
// -> de-esser -> saturator -> limiter
class InnocenziVoiceStripAudioProcessor : public juce::AudioProcessor
{
public:
    InnocenziVoiceStripAudioProcessor();
    ~InnocenziVoiceStripAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Innocenzi Voice Strip"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> gr1176Db { 0.0f };
    std::atomic<float> grLa2aDb { 0.0f };
    std::atomic<float> grLimiterDb { 0.0f };
    std::atomic<float> outputDb { -60.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float param (const char* id) const { auto* v = apvts.getRawParameterValue (id); return v != nullptr ? v->load() : 0.0f; }

    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        float x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        void reset() { x1 = x2 = y1 = y2 = 0; }
        float process (float x)
        {
            float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            return y;
        }
        void setHighPass (double sr, float freq, float q);
        void setLowShelf (double sr, float freq, float gainDb);
        void setHighShelf (double sr, float freq, float gainDb);
        void setPeak (double sr, float freq, float q, float gainDb);
        void setBandPass (double sr, float freq, float q);
    };

    // 4x oversampling (2 half-band stages, polyphase IIR = low CPU on
    // old Intel Macs, integer latency reported to the host). The whole
    // nonlinear chain runs at 4x the host rate inside processChain().
    juce::dsp::Oversampling<float> oversampler {
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false, true };
    juce::AudioBuffer<float> monoScratch;
    int preparedBlockSize = 0;
    double baseSampleRate = 44100.0;
    void processChain (juce::AudioBuffer<float>& buffer);
    double sampleRate = 44100.0; // = 4x base rate inside processChain
    float adaaPrev[2][14] = {}; // per-stage ADAA state
    // Per channel: HPF, Neve low shelf, Neve mid bell, Neve high shelf, de-esser band
    std::array<std::array<Biquad, 5>, 2> filters;

    float env1176 = 0.0f, gain1176 = 1.0f;
    float envLaFast = 0.0f, envLaSlow = 0.0f, gainLa = 1.0f;
    float deessEnv = 0.0f;
    float limiterGain = 1.0f;
    float satLp[2] = { 0.0f, 0.0f };
    // Harmonic-model state: Neve input-transformer LF saturation, LA-2A tube HF softening
    float neveLf[2] = { 0.0f, 0.0f };
    float laTubeLp[2] = { 0.0f, 0.0f };
    float soloLp[2] = { 0.0f, 0.0f };
    float soloTxLf[2] = { 0.0f, 0.0f }; // 610 input transformer LF flux
    float fetTxLf[2] = { 0.0f, 0.0f };  // 1176 output transformer LF flux
    float vuEnv = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziVoiceStripAudioProcessor)
};

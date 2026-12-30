#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <cmath>

// Innocenzi 1081: model of the Neve 1081 channel amplifier from its
// technical manual schematics: 10468 input transformer, BA338 preamp
// card, BA340 class A/B output card, LO2567 output transformer,
// 4-band switched EQ with Hi-Q mids, HP/LP filters.
class Innocenzi1081Processor : public juce::AudioProcessor
{
public:
    Innocenzi1081Processor();
    ~Innocenzi1081Processor() override = default;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Innocenzi 1081"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& dest) override;
    void setStateInformation (const void* data, int size) override;

    juce::AudioProcessorValueTreeState apvts;
    struct Biquad
    {
        float b0=1,b1=0,b2=0,a1=0,a2=0,x1=0,x2=0,y1=0,y2=0;
        float process (float x)
        {
            float y = b0*x + b1*x1 + b2*x2 - a1*y1 - a2*y2;
            x2=x1; x1=x; y2=y1; y1=y; return y;
        }
        void set (float nb0,float nb1,float nb2,float na1,float na2)
        { b0=nb0;b1=nb1;b2=nb2;a1=na1;a2=na2; }
    };
    std::atomic<float> outputDb { -60.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    // 4x oversampling (polyphase IIR half-band stages, integer latency
    // reported to the host); whole circuit chain runs at 4x in processChain.
    juce::dsp::Oversampling<float> oversampler {
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false, true };
    juce::AudioBuffer<float> monoScratch;
    int preparedBlockSize = 0;
    double baseSampleRate = 44100.0;
    void processChain (juce::AudioBuffer<float>& buffer);
    double sr = 44100.0; // = 4x base rate inside processChain
    float adaaPrev[2][9] = {};
    Biquad filt[2][6];
    float inTxLf[2] = {0,0}, outTxLf[2] = {0,0}, hfSoft[2] = {0,0};
    float vuEnv = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Innocenzi1081Processor)
};

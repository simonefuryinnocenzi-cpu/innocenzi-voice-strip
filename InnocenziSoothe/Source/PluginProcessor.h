#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>

// Innocenzi Soothe: dynamic resonance suppressor.
// A bank of peaking biquads across the spectrum; each band's level is
// compared with its neighbours and with the broadband level, and bands
// that spike above the local average are pulled down only while they spike.
class InnocenziSootheProcessor : public juce::AudioProcessor
{
public:
    InnocenziSootheProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Innocenzi Soothe"; }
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
    static constexpr int numBands = 28;
    std::array<std::atomic<float>, numBands> bandReductionDb {};
    std::array<std::atomic<float>, numBands> bandLevelDb {};
    std::atomic<float> maxReductionDb { 0.0f };

private:
    struct Biquad
    {
        float b0=1,b1=0,b2=0,a1=0,a2=0,x1=0,x2=0,y1=0,y2=0;
        float process (float x) { float y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2; x2=x1;x1=x;y2=y1;y1=y; return y; }
        void reset() { x1=x2=y1=y2=0; }
    };
    struct Band
    {
        float freq=1000, q=2.0f;
        Biquad peak[2];       // dynamic peaking cut (applied)
        Biquad detector[2];   // bandpass for level detection
        float env=0, gainDb=0;
    };
    std::array<Band, numBands> bands;
    double sr = 44100.0;
    float broadbandEnv = 0;
    void updatePeakCoeffs (Band& b, float gainDb);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziSootheProcessor)
};

#pragma once
#include <JuceHeader.h>
#include "PultecDsp.h"

// Innocenzi Pultec: EQP-1A style passive EQ written in Faust
// (Source/Pultec.dsp), JUCE wrapper with 4x oversampling, integer
// latency reported to the host, constant-latency IN bypass.
class InnocenziPultecProcessor : public juce::AudioProcessor
{
public:
    InnocenziPultecProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Innocenzi Pultec"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    pultec::Dsp dsp;
    juce::dsp::Oversampling<float> oversampler {
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false, true };
    juce::AudioBuffer<float> monoScratch;
    int preparedBlockSize = 0;
    double baseSampleRate = 44100.0;
    void processChain (juce::AudioBuffer<float>& buffer);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziPultecProcessor)
};

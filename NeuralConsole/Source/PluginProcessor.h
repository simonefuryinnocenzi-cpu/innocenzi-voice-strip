#pragma once
#include <JuceHeader.h>
#include <NAM/dsp.h>
#include <memory>

// Innocenzi Neural Console: NAM (Neural Amp Modeler) player for mixing,
// built for macOS High Sierra where the official NAM/TONE3000 players
// (10.15+) do not run. Two mono-capture slots in series (SATURATION ->
// COMPRESSOR), each run as a linked stereo pair, then 3-band EQ, stereo
// width and a brickwall limiter. Captures are resampled to/from their
// training rate (usually 48 kHz) with Lagrange interpolation.
class InnocenziNeuralConsoleProcessor : public juce::AudioProcessor
{
public:
    InnocenziNeuralConsoleProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Innocenzi Neural Console"; }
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

    // slot 0 = SATURATION, slot 1 = COMPRESSOR. Called from the message
    // thread (editor / state restore). Returns false + error text on failure.
    bool loadModel (int slot, const juce::File& file, juce::String& error);
    void clearModel (int slot);
    juce::String getModelName (int slot) const;
    juce::String getModelInfo (int slot) const; // architecture + rate, or empty

private:
    struct Slot
    {
        std::unique_ptr<nam::DSP> dsp[2]; // linked stereo pair of mono captures
        double modelRate = 48000.0;
        juce::String name, path, architecture;
        juce::LagrangeInterpolator inInterp[2], outInterp[2];
        long long totalHost = 0, totalModel = 0;
        std::vector<float> modelIn[2], modelOut[2], wet[2], dry[2], driven[2];
        bool loaded() const { return dsp[0] != nullptr; }
        void resetStreaming()
        {
            for (auto& i : inInterp) i.reset();
            for (auto& i : outInterp) i.reset();
            totalHost = totalModel = 0;
        }
    };
    Slot slots[2];
    juce::SpinLock slotLock;

    double hostRate = 48000.0;
    int maxBlock = 512;
    float limiterGain = 1.0f;

    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        float x1[2] {}, x2[2] {}, y1[2] {}, y2[2] {};
        void set (double sr, int type, double freq, double q, double gainDb);
        float process (int ch, float x)
        {
            float y = b0 * x + b1 * x1[ch] + b2 * x2[ch] - a1 * y1[ch] - a2 * y2[ch];
            x2[ch] = x1[ch]; x1[ch] = x; y2[ch] = y1[ch]; y1[ch] = y;
            return y;
        }
    };
    Biquad eqLow, eqMid, eqHigh;
    float lastEq[3] { 999.f, 999.f, 999.f };

    void processSlot (Slot& slot, juce::AudioBuffer<float>& buffer,
                      float driveDb, float mix01, float levelDb);
    void updateLatency();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziNeuralConsoleProcessor)
};

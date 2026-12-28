#pragma once
#include <JuceHeader.h>
#include <array>

// Innocenzi Mic Modeller: source microphone is a Shure SM7B (flat switches).
// Each target model applies the difference between the target's published
// frequency response and the SM7B's, approximated with peaking/shelf biquads,
// plus type-dependent transient behaviour (condenser speed, dynamic inertia,
// ribbon softness, tube warmth).
class InnocenziMicModellerProcessor : public juce::AudioProcessor
{
public:
    InnocenziMicModellerProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Innocenzi Mic Modeller"; }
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
    static const char* modelName (int index);
    static int numModels();

private:
    struct Biquad
    {
        float b0=1,b1=0,b2=0,a1=0,a2=0;
        float x1[2]={},x2[2]={},y1[2]={},y2[2]={};
        void setPeak (double sr, double f, double q, double gainDb);
        void setShelf (double sr, double f, double q, double gainDb, bool high);
        float process (float x, int ch)
        {
            float y = b0*x + b1*x1[ch] + b2*x2[ch] - a1*y1[ch] - a2*y2[ch];
            x2[ch]=x1[ch]; x1[ch]=x; y2[ch]=y1[ch]; y1[ch]=y;
            return y;
        }
    };
    static constexpr int kBands = 8;
    std::array<Biquad, kBands> bands;
    Biquad proximityFilter;
    double sampleRate = 44100.0;
    int currentModel = -1;
    float currentAmount = -1.0f;
    float envFast[2] = {}, envSlow[2] = {};
    // Room simulation: feedback delay network tuned per studio
    struct RoomLine { std::vector<float> buf; size_t pos = 0; float lp = 0.0f; };
    std::array<RoomLine, 8> roomLines;
    std::vector<float> predelayBuf;
    size_t predelayPos = 0;
    int currentRoom = -1;
    void updateModel (int model, float amount, float proximityDb);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziMicModellerProcessor)
};

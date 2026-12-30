#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <vector>

struct DetectedNote { int note; double startSec; double endSec; int velocity; };

class InnocenziAudioToMidiProcessor : public juce::AudioProcessor
{
public:
    InnocenziAudioToMidiProcessor();
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Innocenzi Audio to MIDI"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> currentNote { -1 };
    std::atomic<float> currentFreq { 0.0f };
    std::atomic<float> currentLevelDb { -60.0f };
    std::atomic<int> noteCount { 0 };
    std::vector<DetectedNote> recorded;
    juce::CriticalSection recordLock;
    void clearRecording();
    bool exportMidiFile (const juce::File& file, double bpm);

private:
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    double sr = 44100.0;
    // Analogue input stage modelling (analysis path only; the audible
    // passthrough is untouched, so no latency is reported): 4x
    // oversampled input transformer + preamp saturation before YIN,
    // which thickens the fundamental and stabilises pitch tracking.
    juce::dsp::Oversampling<float> oversampler {
        1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false, true };
    juce::AudioBuffer<float> monoScratch;
    int preparedBlockSize = 0;
    float txLf = 0.0f, hfLp = 0.0f;
    float adaaPrev[3] = {};
    std::vector<float> ring;
    int ringPos = 0;
    int sinceAnalysis = 0;
    int activeNote = -1;
    int candidateNote = -1;
    int candidateCount = 0;
    int silenceCount = 0;
    float prevLevelDb = -60.0f;
    float dipLevelDb = 0.0f;
    bool dipped = false;
    double sampleCounter = 0.0;
    double activeStartSec = 0.0;
    double lastPlayheadSec = -1.0;
    bool wasPlaying = false;
    int activeVelocity = 100;
    float detectPitchYin (const std::vector<float>& buf, float minFreq, float maxFreq, float& confidence);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziAudioToMidiProcessor)
};

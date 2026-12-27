#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class InnocenziAudioToMidiEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit InnocenziAudioToMidiEditor (InnocenziAudioToMidiProcessor&);
    ~InnocenziAudioToMidiEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint(); }
    InnocenziAudioToMidiProcessor& processor;
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::TextButton exportButton { "Esporta MIDI" };
    juce::TextButton clearButton { "Cancella note" };
    juce::Label bpmLabel;
    juce::Slider bpmSlider;
    std::unique_ptr<juce::FileChooser> chooser;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziAudioToMidiEditor)
};

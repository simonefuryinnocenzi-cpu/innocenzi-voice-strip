#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class InnocenziTabToMidiEditor : public juce::AudioProcessorEditor
{
public:
    explicit InnocenziTabToMidiEditor (InnocenziTabToMidiProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    InnocenziTabToMidiProcessor& processor;
    juce::TextEditor tabBox;
    juce::TextEditor urlBox;
    juce::TextButton downloadButton { "Scarica tab" };
    juce::Slider bpmSlider;
    juce::TextButton exportButton { "Esporta MIDI" };
    juce::Label statusLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    void exportMidi();
    void downloadTab();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziTabToMidiEditor)
};

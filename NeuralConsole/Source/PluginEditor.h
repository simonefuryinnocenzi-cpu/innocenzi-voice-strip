#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class InnocenziNeuralConsoleEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit InnocenziNeuralConsoleEditor (InnocenziNeuralConsoleProcessor& p);
    ~InnocenziNeuralConsoleEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }
    void chooseModel (int slot);
    InnocenziNeuralConsoleProcessor& processor;
    struct Knob
    {
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ToggleButton inBtns[3] { juce::ToggleButton ("IN"), juce::ToggleButton ("IN"),
                                   juce::ToggleButton ("IN") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> inAtts[3];
    juce::TextButton loadBtns[2] { juce::TextButton ("LOAD"), juce::TextButton ("LOAD") };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String statusText;
    juce::Image knobImage;
    juce::Image panelImage;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziNeuralConsoleEditor)
};

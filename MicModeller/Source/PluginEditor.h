#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class InnocenziMicModellerEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit InnocenziMicModellerEditor (InnocenziMicModellerProcessor& p);
    ~InnocenziMicModellerEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    void timerCallback() override { repaint(); }
    InnocenziMicModellerProcessor& processor;
    juce::ComboBox modelBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAtt;
    struct Knob
    {
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ToggleButton inBtn { "IN" };
    juce::ComboBox roomBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> roomAtt;
    juce::ToggleButton roomOnBtn { "ROOM" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> roomOnAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> inAtt;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziMicModellerEditor)
};

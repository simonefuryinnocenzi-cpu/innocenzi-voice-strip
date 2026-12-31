#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class InnocenziPultecEditor : public juce::AudioProcessorEditor,
                              private juce::Timer
{
public:
    explicit InnocenziPultecEditor (InnocenziPultecProcessor& p);
    ~InnocenziPultecEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }
    InnocenziPultecProcessor& processor;
    struct Knob
    {
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ToggleButton inBtn { "IN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> inAtt;
    juce::Image knobImage;
    juce::Image panelImage;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziPultecEditor)
};

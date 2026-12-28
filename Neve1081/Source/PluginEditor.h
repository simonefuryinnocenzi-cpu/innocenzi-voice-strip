#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>
#include <memory>

class Innocenzi1081Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Innocenzi1081Editor (Innocenzi1081Processor&);
    ~Innocenzi1081Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint(); }
    Innocenzi1081Processor& processor;
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::Colour colour;
        int x=0,y=0,r=44;
    };
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ToggleButton eqInBtn, phantomBtn, hmHiQBtn, lmHiQBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
        eqInAtt, phantomAtt, hmHiQAtt, lmHiQAtt;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Innocenzi1081Editor)
};

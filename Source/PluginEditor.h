#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>
#include <memory>

class StripLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StripLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
};

class InnocenziVoiceStripAudioProcessorEditor
    : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit InnocenziVoiceStripAudioProcessorEditor (InnocenziVoiceStripAudioProcessor&);
    ~InnocenziVoiceStripAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }
    void applyPreset (int index);

    InnocenziVoiceStripAudioProcessor& processor;
    StripLookAndFeel lookAndFeel;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        int section = 0;
    };
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ToggleButton inButtons[7];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> inAttachments[7];
    juce::TextButton presetClean { "Clean" }, presetGrunge { "Grunge Vocal" },
                     presetIntimate { "Intimate" };
    juce::Rectangle<int> meterBounds;
    juce::Rectangle<int> vuBounds;
    float vuDisplayDb = -60.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziVoiceStripAudioProcessorEditor)
};

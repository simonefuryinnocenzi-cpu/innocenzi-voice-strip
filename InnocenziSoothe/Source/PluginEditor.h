#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class InnocenziSootheEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit InnocenziSootheEditor (InnocenziSootheProcessor&);
    ~InnocenziSootheEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint (displayArea); }
    InnocenziSootheProcessor& proc;
    juce::Slider depth, detail, mix, maxCut, tilt, attack, release, lowFreq, highFreq;
    juce::TextButton softBtn { "SOFT" }, hardBtn { "HARD" }, inBtn { "IN" }, deltaBtn { "DELTA" }, latBtn { "LOW LAT" };
    juce::Label depthL { {}, "DEPTH" }, detailL { {}, "DETAIL" }, mixL { {}, "MIX" }, maxCutL { {}, "MAX CUT" }, tiltL { {}, "TILT" }, attackL { {}, "ATTACK" }, releaseL { {}, "RELEASE" }, lowFreqL { {}, "LOW" }, highFreqL { {}, "HIGH" };
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> depthA, detailA, mixA, maxCutA, tiltA, attackA, releaseA, lowFreqA, highFreqA;
    std::unique_ptr<BA> inA, deltaA, latA;
    juce::Rectangle<int> displayArea;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziSootheEditor)
};

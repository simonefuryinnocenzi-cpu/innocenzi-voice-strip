#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class InnocenziTabToMidiEditor : public juce::AudioProcessorEditor,
                                 public juce::ListBoxModel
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
    juce::TextEditor searchBox;
    juce::TextButton searchButton { "Cerca" };
    juce::ListBox resultsList;
    juce::StringArray resultTitles;
    juce::StringArray resultUrls;
    juce::Slider bpmSlider;
    juce::TextButton exportButton { "Esporta MIDI" };
    juce::Label statusLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    void exportMidi();
    void downloadTab();
    void searchTabs();
    int getNumRows() override { return resultTitles.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InnocenziTabToMidiEditor)
};

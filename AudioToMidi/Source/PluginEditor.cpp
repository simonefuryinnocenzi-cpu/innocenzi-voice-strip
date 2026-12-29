#include "PluginEditor.h"
#include "PanelHyper.h"
#include <cmath>

static const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

InnocenziAudioToMidiEditor::InnocenziAudioToMidiEditor (InnocenziAudioToMidiProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    struct Def { const char* id; const char* label; };
    static const Def defs[] = {
        { "threshold", "Gate dB" }, { "sensitivity", "Sensibilita" },
        { "minNote", "Nota min" }, { "maxNote", "Nota max" },
        { "hold", "Hold ms" }, { "transpose", "Trasponi" }
    };
    for (auto& def : defs)
    {
        auto knob = std::make_unique<Knob>();
        knob->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 20);
        knob->slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffc08a4e));
        knob->slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe8e6e1));
        knob->label.setText (def.label, juce::dontSendNotification);
        knob->label.setJustificationType (juce::Justification::centred);
        knob->label.setColour (juce::Label::textColourId, juce::Colour (0xffa7a49c));
        knob->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, def.id, knob->slider);
        knob->slider.setAlpha (0.0f);
        addAndMakeVisible (knob->slider);
        knob->label.setVisible (false);
        addAndMakeVisible (knob->label);
        knobs.push_back (std::move (knob));
    }

    bpmLabel.setText ("BPM export", juce::dontSendNotification);
    bpmLabel.setColour (juce::Label::textColourId, juce::Colour (0xffa7a49c));
    bpmSlider.setRange (40, 240, 1);
    bpmSlider.setValue (120);
    bpmSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 22);
    addAndMakeVisible (bpmLabel);
    addAndMakeVisible (bpmSlider);

    exportButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Salva file MIDI",
            juce::File::getSpecialLocation (juce::File::userDesktopDirectory)
                .getChildFile ("innocenzi-audio-to-midi.mid"), "*.mid");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode
                              | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            {
                auto file = fc.getResult();
                if (file != juce::File{})
                    processor.exportMidiFile (file.withFileExtension ("mid"),
                                              bpmSlider.getValue());
            });
    };
    clearButton.onClick = [this] { processor.clearRecording(); };
    addAndMakeVisible (exportButton);
    addAndMakeVisible (clearButton);

    setResizable (true, true);
    setResizeLimits (304, 172, 1520, 860); // zoom 40% - 200%
    getConstrainer()->setFixedAspectRatio (760.0 / 430.0);
    setSize (608, 344); // opens at 80%, drag corner to zoom
    startTimerHz (20);
}

InnocenziAudioToMidiEditor::~InnocenziAudioToMidiEditor() { stopTimer(); }

void InnocenziAudioToMidiEditor::paint (juce::Graphics& g)
{
    static juce::Image bg = []
    {
        juce::MemoryOutputStream mos;
        juce::Base64::convertFromBase64 (mos, panelHyperBase64);
        return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
    }();
    if (bg.isValid())
        g.drawImage (bg, juce::Rectangle<float> (0, 0, 760, 430), juce::RectanglePlacement::fillDestination);
    else
        g.fillAll (juce::Colour (0xff17181a));
    // live note over the amber display
    int note = processor.currentNote.load();
    float freq = processor.currentFreq.load();
    g.setColour (juce::Colour (0xcc1a0d02));
    g.fillRoundedRectangle (juce::Rectangle<float> (438, 128, 150, 118), 8.0f);
    g.setColour (juce::Colour (0xffffa028));
    g.setFont (juce::Font (52.0f, juce::Font::bold));
    juce::String text = note >= 0
        ? juce::String (noteNames[note % 12]) + juce::String (note / 12 - 1)
        : "--";
    g.drawText (text, 438, 132, 150, 62, juce::Justification::centred);
    g.setFont (juce::Font (17.0f, juce::Font::bold));
    g.drawText (freq > 0 ? juce::String (freq, 1) + " Hz" : juce::String(),
                438, 196, 150, 24, juce::Justification::centred);
    g.setFont (juce::Font (15.0f, juce::Font::bold));
    g.drawText ("Note: " + juce::String (processor.noteCount.load()),
                438, 220, 150, 22, juce::Justification::centred);
    // pointer lines over photographed knobs
    for (auto& knob : knobs)
    {
        auto b = knob->slider.getBounds().toFloat();
        float cx = b.getCentreX(), cy = b.getCentreY();
        float r = 26.0f;
        double norm = knob->slider.valueToProportionOfLength (knob->slider.getValue());
        float ang = juce::MathConstants<float>::pi * 0.75f
                  + (float) norm * juce::MathConstants<float>::pi * 1.5f;
        g.setColour (juce::Colours::white);
        g.drawLine (cx + r*0.35f*std::cos(ang), cy + r*0.35f*std::sin(ang),
                    cx + r*std::cos(ang), cy + r*std::sin(ang), 4.0f);
    }
}

void InnocenziAudioToMidiEditor::resized()
{
    setTransform (juce::AffineTransform::scale ((float) getWidth() / 760.0f));
    const int pos[6][2] = { {135,140}, {55,140}, {215,140}, {215,212}, {610,140}, {695,140} };
    for (int i = 0; i < (int) knobs.size() && i < 6; ++i)
        knobs[(size_t)i]->slider.setBounds (pos[i][0]-34, pos[i][1]-34, 68, 68);
    bpmLabel.setBounds (28, 392, 90, 24);
    bpmSlider.setBounds (118, 392, 200, 24);
    exportButton.setBounds (420, 388, 150, 36);
    clearButton.setBounds (582, 388, 150, 36);
}

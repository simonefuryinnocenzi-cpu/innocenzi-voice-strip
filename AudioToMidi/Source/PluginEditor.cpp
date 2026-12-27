#include "PluginEditor.h"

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
        addAndMakeVisible (knob->slider);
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

    setSize (760, 430);
    startTimerHz (20);
}

InnocenziAudioToMidiEditor::~InnocenziAudioToMidiEditor() { stopTimer(); }

void InnocenziAudioToMidiEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff17181a));
    g.setColour (juce::Colour (0xff26282c));
    g.fillRoundedRectangle (getLocalBounds().reduced (8).toFloat(), 14.0f);
    g.setColour (juce::Colour (0xff3d4046));
    g.drawRoundedRectangle (getLocalBounds().reduced (8).toFloat(), 14.0f, 1.5f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), 40.0f,
                                              juce::Font::bold | juce::Font::italic)));
    g.drawText ("Innocenzi", 28, 14, 300, 50, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffc08a4e));
    g.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold | juce::Font::italic)));
    g.drawText ("Audio to MIDI", 30, 62, 300, 30, juce::Justification::centredLeft);

    // big note display
    auto display = juce::Rectangle<float> (400, 18, 330, 92);
    g.setColour (juce::Colour (0xffede8dc));
    g.fillRoundedRectangle (display, 10.0f);
    g.setColour (juce::Colour (0xff3d4046));
    g.drawRoundedRectangle (display, 10.0f, 2.0f);
    int note = processor.currentNote.load();
    g.setColour (juce::Colour (0xff2a2a28));
    g.setFont (juce::Font (juce::FontOptions (44.0f, juce::Font::bold)));
    juce::String text = note >= 0
        ? juce::String (noteNames[note % 12]) + juce::String (note / 12 - 1)
        : "--";
    g.drawText (text, display.toNearestInt(), juce::Justification::centred);
    g.setFont (juce::Font (juce::FontOptions (14.0f)));
    float freq = processor.currentFreq.load();
    g.drawText (freq > 0 ? juce::String (freq, 1) + " Hz" : juce::String(),
                display.toNearestInt().removeFromBottom (24), juce::Justification::centred);

    // level meter
    auto meter = juce::Rectangle<int> (28, 118, 704, 16);
    g.setColour (juce::Colour (0xff1e2023));
    g.fillRoundedRectangle (meter.toFloat(), 6.0f);
    float db = processor.currentLevelDb.load();
    float frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    g.setColour (db > -6.0f ? juce::Colour (0xffb5453a) : juce::Colour (0xffc08a4e));
    g.fillRoundedRectangle (meter.withWidth ((int) (meter.getWidth() * frac)).toFloat(), 6.0f);

    g.setColour (juce::Colour (0xffe8e6e1));
    g.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
    g.drawText ("Note registrate: " + juce::String (processor.noteCount.load()),
                28, 146, 400, 24, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffa7a49c));
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText ("Canta o suona sulla traccia, poi Esporta MIDI e trascina il file su una traccia strumento in Logic.",
                28, 170, 704, 22, juce::Justification::centredLeft);
}

void InnocenziAudioToMidiEditor::resized()
{
    int x = 28;
    for (auto& knob : knobs)
    {
        knob->label.setBounds (x, 206, 108, 20);
        knob->slider.setBounds (x, 228, 108, 108);
        x += 118;
    }
    bpmLabel.setBounds (28, 356, 90, 24);
    bpmSlider.setBounds (118, 356, 240, 24);
    exportButton.setBounds (420, 350, 150, 36);
    clearButton.setBounds (582, 350, 150, 36);
}

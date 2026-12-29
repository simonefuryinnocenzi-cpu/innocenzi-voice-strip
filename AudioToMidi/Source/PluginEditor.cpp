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
        knob->slider.setAlpha (1.0f);
        addAndMakeVisible (knob->slider);
        knob->label.setVisible (true);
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

static void drawRotatingCap (juce::Graphics& g, float cx, float cy, float r, double norm,
                             juce::Colour body, juce::Colour pointerColour)
{
    float ang = juce::MathConstants<float>::pi * 0.75f
              + (float) norm * juce::MathConstants<float>::pi * 1.5f;
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (cx - r + 3, cy - r + 9, r * 2, r * 2);
    for (int i = 8; i >= 1; --i)
    {
        g.setColour (body.darker (0.55f));
        g.fillEllipse (cx - r, cy - r + (float) i, r * 2, r * 2);
    }
    // knurled edge rotates with the knob
    for (int i = 0; i < 36; ++i)
    {
        float a = ang + i * juce::MathConstants<float>::twoPi / 36.0f;
        g.setColour (body.brighter (0.5f).withAlpha (0.8f));
        g.drawLine (cx + (r - 4) * std::cos (a), cy + (r - 4) * std::sin (a),
                    cx + r * std::cos (a), cy + r * std::sin (a), 2.0f);
    }
    juce::ColourGradient dome (body.brighter (0.65f), cx - r * 0.45f, cy - r * 0.65f,
                               body.darker (0.45f), cx + r * 0.55f, cy + r * 0.75f, false);
    g.setGradientFill (dome);
    g.fillEllipse (cx - r + 3, cy - r + 3, (r - 3) * 2, (r - 3) * 2);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.fillEllipse (cx - r * 0.52f, cy - r + 7, r * 0.85f, r * 0.36f);
    // pointer fin fixed to the cap, exactly through centre
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawLine (cx + 1.5f, cy + 1.5f, cx + (r - 7) * std::cos (ang) + 1.5f,
                cy + (r - 7) * std::sin (ang) + 1.5f, 7.0f);
    g.setColour (pointerColour);
    g.drawLine (cx, cy, cx + (r - 7) * std::cos (ang), cy + (r - 7) * std::sin (ang), 6.0f);
    g.setColour (body.darker (0.7f));
    g.fillEllipse (cx - 5, cy - 5, 10, 10);
}

void InnocenziAudioToMidiEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 760.0f));
    juce::ColourGradient panel (juce::Colour (0xffb81f24), 0, 0,
                                juce::Colour (0xff6e0f14), 0, 430, false);
    g.setGradientFill (panel);
    g.fillRect (0, 0, 760, 430);
    juce::Random rng (7);
    for (int i = 0; i < 500; ++i)
    {
        float x = rng.nextFloat() * 760, y = rng.nextFloat() * 430;
        g.setColour (juce::Colours::white.withAlpha (0.015f + rng.nextFloat() * 0.04f));
        g.drawLine (x, y, x + 30 + rng.nextFloat() * 120, y, 1.0f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.drawRoundedRectangle (6, 6, 748, 418, 14, 2.5f);
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 38.0f, juce::Font::bold | juce::Font::italic));
    g.setColour (juce::Colours::white);
    g.drawText ("Innocenzi", 28, 16, 300, 48, juce::Justification::centredLeft);
    g.setFont (juce::Font (21.0f, juce::Font::bold | juce::Font::italic));
    g.setColour (juce::Colour (0xffffd28a));
    g.drawText ("Audio to MIDI  v3", 30, 64, 300, 28, juce::Justification::centredLeft);
    auto display = juce::Rectangle<float> (420, 20, 310, 92);
    g.setColour (juce::Colour (0xff1a0d02));
    g.fillRoundedRectangle (display, 10.0f);
    g.setColour (juce::Colour (0xffffb84d));
    g.drawRoundedRectangle (display, 10.0f, 2.0f);
    int note = processor.currentNote.load();
    g.setFont (juce::Font (44.0f, juce::Font::bold));
    juce::String text = note >= 0
        ? juce::String (noteNames[note % 12]) + juce::String (note / 12 - 1) : "--";
    g.drawText (text, display.toNearestInt(), juce::Justification::centred);
    g.setFont (juce::Font (14.0f));
    float freq = processor.currentFreq.load();
    g.drawText (freq > 0 ? juce::String (freq, 1) + " Hz" : juce::String(),
                display.toNearestInt().removeFromBottom (24), juce::Justification::centred);
    auto meter = juce::Rectangle<int> (28, 122, 704, 14);
    g.setColour (juce::Colour (0xff3a0a0d));
    g.fillRoundedRectangle (meter.toFloat(), 6.0f);
    float db = processor.currentLevelDb.load();
    float frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    g.setColour (juce::Colour (0xffffb84d));
    g.fillRoundedRectangle (meter.withWidth ((int) (meter.getWidth() * frac)).toFloat(), 6.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (16.0f, juce::Font::bold));
    g.drawText ("Note registrate: " + juce::String (processor.noteCount.load()),
                28, 146, 400, 24, juce::Justification::centredLeft);
    g.setFont (juce::Font (13.0f));
    g.drawText ("Canta o suona, poi Esporta MIDI e trascina il file su una traccia strumento.",
                28, 170, 704, 22, juce::Justification::centredLeft);
}

void InnocenziAudioToMidiEditor::resized()
{
    float scaleF = (float) getWidth() / 760.0f;
    auto SB = [scaleF] (juce::Rectangle<int> r) { return juce::Rectangle<float> (r.getX()*scaleF, r.getY()*scaleF, r.getWidth()*scaleF, r.getHeight()*scaleF).toNearestInt(); };
    int x = 28;
    for (auto& knob : knobs)
    {
        knob->label.setBounds (SB (juce::Rectangle<int> (x, 206, 108, 20)));
        knob->slider.setBounds (SB (juce::Rectangle<int> (x, 228, 108, 108)));
        x += 118;
    }
    bpmLabel.setBounds (SB (juce::Rectangle<int> (28, 392, 90, 24)));
    bpmSlider.setBounds (SB (juce::Rectangle<int> (118, 392, 200, 24)));
    exportButton.setBounds (SB (juce::Rectangle<int> (420, 388, 150, 36)));
    clearButton.setBounds (SB (juce::Rectangle<int> (582, 388, 150, 36)));
}

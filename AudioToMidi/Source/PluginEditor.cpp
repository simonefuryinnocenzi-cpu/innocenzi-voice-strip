#include "PluginEditor.h"
#include "PanelHyper.h"
#include "KnobPhoto.h"
#include "FaderCap.h"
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

    bpmLabel.setText ("BPM", juce::dontSendNotification);
    bpmLabel.setColour (juce::Label::textColourId, juce::Colour (0xffa7a49c));
    bpmSlider.setRange (40, 240, 1);
    bpmSlider.setValue (120);
    bpmSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    bpmSlider.setAlpha (0.0f); // drawn fader overlays it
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


static void drawEngraved (juce::Graphics& g, const juce::String& text,
                          juce::Rectangle<int> area, juce::Colour colour,
                          juce::Justification just = juce::Justification::centred)
{
    for (int i = 3; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawText (text, area.translated (i, i), just); }
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawText (text, area.translated (0, -1), just);
    g.setColour (colour);
    g.drawText (text, area, just);
}

void InnocenziAudioToMidiEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 760.0f));
    auto loadImg = [] (const char* b64)
    {
        juce::MemoryOutputStream mos;
        juce::Base64::convertFromBase64 (mos, b64);
        return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
    };
    static juce::Image shell = loadImg (panelHyperBase64);
    static juce::Image knobImg = loadImg (knobPhotoBase64);
    if (shell.isValid())
        g.drawImage (shell, juce::Rectangle<float> (0, 0, 760, 430),
                     juce::RectanglePlacement::fillDestination);
    else
        g.fillAll (juce::Colour (0xff6e0f14));
    // note recognition display, detached from the LED bar
    auto display = juce::Rectangle<float> (370, 42, 290, 86);
    g.setColour (juce::Colour (0xff100a04));
    g.fillRoundedRectangle (display, 10.0f);
    g.setColour (juce::Colour (0xffffb84d));
    g.drawRoundedRectangle (display, 10.0f, 3.0f);
    int note = processor.currentNote.load();
    g.setFont (juce::Font (42.0f, juce::Font::bold | juce::Font::italic));
    juce::String text = note >= 0
        ? juce::String (noteNames[note % 12]) + juce::String (note / 12 - 1) : "--";
    g.drawText (text, display.toNearestInt().withTrimmedBottom (24),
                juce::Justification::centred);
    g.setFont (juce::Font (15.0f));
    float freq = processor.currentFreq.load();
    g.drawText (freq > 0 ? juce::String (freq, 1) + " Hz" : juce::String(),
                display.toNearestInt().removeFromBottom (28),
                juce::Justification::centred);
    // LED level bar
    g.setColour (juce::Colour (0xff0a0a0c));
    g.fillRoundedRectangle (28, 178, 704, 22, 6.0f);
    g.setColour (juce::Colour (0xffffd696));
    g.drawRoundedRectangle (28, 178, 704, 22, 6.0f, 2.0f);
    float db = processor.currentLevelDb.load();
    float frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    for (int i = 0; i < 36; ++i)
    {
        juce::Colour c = i < 24 ? juce::Colour (0xff3cdc5a)
                       : i < 31 ? juce::Colour (0xffffc83c)
                                : juce::Colour (0xffe63c32);
        if (i / 36.0f > frac) c = c.withMultipliedBrightness (0.2f);
        g.setColour (c);
        g.fillRect (36.0f + i * 19.0f, 183.0f, 13.0f, 12.0f);
    }
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (15.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("Note registrate: " + juce::String (processor.noteCount.load()),
                28, 206, 400, 22, juce::Justification::centredLeft);
    static const char* labels[6] = { "Gate", "Sens.", "Nota min",
                                     "Nota max", "Hold", "Trasponi" };
    for (int i = 0; i < 6 && i < (int) knobs.size(); ++i)
    {
        float cx = 82.0f + i * 118.0f, cy = 302.0f;
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - 40, cy - 34, 80, 80);
        g.setColour (juce::Colour (0xff1c1a18));
        g.fillEllipse (cx - 39, cy - 39, 78, 78);
        g.setColour (juce::Colour (0xffe6d2aa));
        g.drawEllipse (cx - 39, cy - 39, 78, 78, 3.0f);
        g.setColour (juce::Colours::white);
        for (int t = 0; t < 11; ++t)
        {
            float a = juce::MathConstants<float>::pi * (0.75f + t * 0.15f);
            g.drawLine (cx + 41 * std::cos (a), cy + 41 * std::sin (a),
                        cx + 45 * std::cos (a), cy + 45 * std::sin (a), 2.0f);
        }
        double norm = knobs[(size_t) i]->slider.valueToProportionOfLength (
            knobs[(size_t) i]->slider.getValue());
        float ang = juce::MathConstants<float>::pi * 0.75f
                  + (float) norm * juce::MathConstants<float>::pi * 1.5f;
        if (knobImg.isValid())
        {
            juce::Graphics::ScopedSaveState save (g);
            g.addTransform (juce::AffineTransform::rotation (
                                ang + juce::MathConstants<float>::halfPi, cx, cy));
            g.drawImage (knobImg, juce::Rectangle<float> (cx - 35, cy - 35, 70, 70),
                         juce::RectanglePlacement::fillDestination);
        }
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (15.0f, juce::Font::bold | juce::Font::italic));
        g.drawText (labels[i], (int) cx - 55, (int) cy - 62, 110, 20,
                    juce::Justification::centred);
    }

    // BPM fader drawn over the invisible slider
    {
        float x0 = 92, x1 = 360, cy = 400;
        g.setColour (juce::Colour (0xff14100e));
        g.fillRoundedRectangle (x0, cy - 6, x1 - x0, 12, 6);
        g.setColour (juce::Colour (0xffffd696));
        g.drawRoundedRectangle (x0, cy - 6, x1 - x0, 12, 6, 2.0f);
        for (int i = 0; i <= 10; ++i)
        {
            float tx = x0 + i * (x1 - x0) / 10.0f;
            g.setColour (juce::Colours::white.withAlpha (0.85f));
            g.drawLine (tx, cy - 12, tx, cy - 6, 2.0f);
        }
        float t = (float) ((bpmSlider.getValue() - 40.0) / 200.0);
        float tx = x0 + t * (x1 - x0);
        {
            juce::MemoryOutputStream mos;
            juce::Base64::convertFromBase64 (mos, faderCapBase64);
            auto mb = mos.getMemoryBlock();
            auto cap = juce::ImageFileFormat::loadFrom (mb.getData(), mb.getSize());
            if (cap.isValid())
                g.drawImage (cap, juce::Rectangle<float> (tx - 32, cy - 20, 64, 40),
                             juce::RectanglePlacement::stretchToFit);
        }
        g.setFont (juce::Font (16.0f, juce::Font::bold | juce::Font::italic));
        g.setColour (juce::Colour (0xffffd28a));
        g.drawText (juce::String ((int) bpmSlider.getValue()), 368, 388, 52, 24,
                    juce::Justification::centredLeft);
    }
    // lacquer gloss + vignette: everything seated in the shell
    {
        juce::Path gloss;
        gloss.addQuadrilateral (0, 0, 420, 0, 180, 430, 0, 430);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillPath (gloss);
        juce::Path gloss2;
        gloss2.addQuadrilateral (520, 0, 640, 0, 400, 430, 300, 430);
        g.setColour (juce::Colours::white.withAlpha (0.045f));
        g.fillPath (gloss2);
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.drawRoundedRectangle (4, 4, 752, 422, 14.0f, 6.0f);
    }
}

void InnocenziAudioToMidiEditor::resized()
{
    float scaleF = (float) getWidth() / 760.0f;
    auto SB = [scaleF] (juce::Rectangle<int> r) { return juce::Rectangle<float> (r.getX()*scaleF, r.getY()*scaleF, r.getWidth()*scaleF, r.getHeight()*scaleF).toNearestInt(); };
    int x = 28;
    for (auto& knob : knobs)
    {
        knob->label.setBounds (SB (juce::Rectangle<int> (x, 240, 108, 20)));
        knob->slider.setBounds (SB (juce::Rectangle<int> (x + 4, 252, 100, 100)));
        x += 118;
    }
    bpmLabel.setBounds (SB (juce::Rectangle<int> (28, 390, 52, 24)));
    bpmSlider.setBounds (SB (juce::Rectangle<int> (84, 384, 320, 34))); // BPM fader
    exportButton.setBounds (SB (juce::Rectangle<int> (420, 388, 150, 36)));
    clearButton.setBounds (SB (juce::Rectangle<int> (582, 388, 150, 36)));
}
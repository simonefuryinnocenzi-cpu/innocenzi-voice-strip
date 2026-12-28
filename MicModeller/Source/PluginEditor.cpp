#include "PluginEditor.h"
#include "Panel.h"
#include <cmath>

// Innocenzi Mic Modeller, designed from scratch as one integrated panel:
// left section = microphone model (source Shure SM7B), right section =
// studio room simulation with Dry/Wet. Bronze worn metal, engraved labels,
// raised sections, 3D knobs drawn under invisible rotary sliders.
namespace
{
const int knobPos[5][2] = { {125,315}, {265,315}, {405,315}, {545,315}, {862,315} };
const int knobR[5] = { 48, 48, 48, 48, 62 };
const char* knobLabels[5] = { "AMOUNT", "PROXIMITY", "AIR", "OUTPUT", "DRY / WET" };

void drawKnob (juce::Graphics& g, float cx, float cy, float r, double norm)
{
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (cx - r + 4, cy - r + 13, r * 2 + 2, r * 2 + 2);
    for (int i = 11; i >= 1; --i)
    {
        g.setColour (juce::Colour (0xff1a1612));
        g.fillEllipse (cx - r, cy - r + (float) i, r * 2, r * 2);
    }
    juce::ColourGradient dome (juce::Colour (0xff7a6a58), cx - r * 0.4f, cy - r * 0.6f,
                               juce::Colour (0xff241c14), cx + r * 0.5f, cy + r * 0.7f, false);
    g.setGradientFill (dome);
    g.fillEllipse (cx - r + 4, cy - r + 4, (r - 4) * 2, (r - 4) * 2);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.fillEllipse (cx - r * 0.5f, cy - r + 8, r * 0.85f, r * 0.38f);
    float ang = juce::MathConstants<float>::pi * 0.75f
              + (float) norm * juce::MathConstants<float>::pi * 1.5f;
    g.setColour (juce::Colour (0xffffb84d));
    g.drawLine (cx, cy, cx + (r - 11) * std::cos (ang), cy + (r - 11) * std::sin (ang), 6.0f);
    g.setColour (juce::Colour (0xff14100c));
    g.fillEllipse (cx - 6, cy - 6, 12, 12);
}
} // namespace

InnocenziMicModellerEditor::InnocenziMicModellerEditor (InnocenziMicModellerProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    for (int i = 0; i < InnocenziMicModellerProcessor::numModels(); ++i)
        modelBox.addItem (InnocenziMicModellerProcessor::modelName (i), i + 1);
    for (auto* box : { &modelBox, &roomBox })
    {
        box->setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff181109));
        box->setColour (juce::ComboBox::textColourId, juce::Colour (0xffffb84d));
        box->setColour (juce::ComboBox::outlineColourId, juce::Colour (0xffffb84d));
        addAndMakeVisible (*box);
    }
    modelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, "model", modelBox);
    roomBox.addItem ("Sunset Sound", 1);
    roomBox.addItem ("Abbey Road Studio Two", 2);
    roomBox.addItem ("Sound City Studio A", 3);
    roomAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, "room", roomBox);

    for (auto* id : { "amount", "proximity", "air", "output", "dryWet" })
    {
        auto k = std::make_unique<Knob>();
        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k->slider.setAlpha (0.0f);
        addAndMakeVisible (k->slider);
        k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, id, k->slider);
        knobs.push_back (std::move (k));
    }
    for (auto* b : { &inBtn, &roomOnBtn })
    {
        b->setColour (juce::ToggleButton::textColourId, juce::Colours::white);
        b->setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffff9620));
        addAndMakeVisible (*b);
    }
    inAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "in", inBtn);
    roomOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "roomOn", roomOnBtn);
    setResizable (true, true);
    setResizeLimits (440, 190, 2200, 950); // zoom 40% - 200%
    getConstrainer()->setFixedAspectRatio (1100.0 / 475.0);
    setSize (880, 380); // opens at 80%, drag corner to zoom
    startTimerHz (12);
}

InnocenziMicModellerEditor::~InnocenziMicModellerEditor() {}

void InnocenziMicModellerEditor::resized()
{
    setTransform (juce::AffineTransform::scale ((float) getWidth() / 1100.0f));
    modelBox.setBounds (70, 178, 430, 44);
    roomBox.setBounds (695, 178, 250, 44);
    roomOnBtn.setBounds (958, 178, 74, 44);
    inBtn.setBounds (1028, 24, 56, 30);
    for (int i = 0; i < 5; ++i)
        knobs[(size_t) i]->slider.setBounds (knobPos[i][0] - knobR[i] - 8,
                                             knobPos[i][1] - knobR[i] - 8,
                                             (knobR[i] + 8) * 2, (knobR[i] + 8) * 2);
}

void InnocenziMicModellerEditor::paint (juce::Graphics& g)
{
    static juce::Image bg = []
    {
        juce::MemoryOutputStream mos;
        juce::Base64::convertFromBase64 (mos, panelBase64);
        return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
    }();
    if (bg.isValid())
        g.drawImage (bg, juce::Rectangle<float> (0, 0, 1100, 475),
                     juce::RectanglePlacement::fillDestination);
    else
        g.fillAll (juce::Colour (0xff241a10));
    // live pointer lines over the photographed knobs
    for (int i = 0; i < 5; ++i)
    {
        double norm = knobs[(size_t) i]->slider.valueToProportionOfLength (
            knobs[(size_t) i]->slider.getValue());
        float ang = juce::MathConstants<float>::pi * 0.75f
                  + (float) norm * juce::MathConstants<float>::pi * 1.5f;
        float cx = (float) knobPos[i][0], cy = (float) knobPos[i][1];
        float r = (float) knobR[i];
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawLine (cx + 1.5f, cy + 1.5f,
                    cx + (r - 11) * std::cos (ang) + 1.5f,
                    cy + (r - 11) * std::sin (ang) + 1.5f, 7.0f);
        g.setColour (juce::Colour (0xffffb84d));
        g.drawLine (cx, cy, cx + (r - 11) * std::cos (ang),
                    cy + (r - 11) * std::sin (ang), 6.0f);
    }
}

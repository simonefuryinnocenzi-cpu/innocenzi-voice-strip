#include "PluginEditor.h"
#include "Panel.h"
#include <cmath>

// Innocenzi Mic Modeller, designed from scratch as one integrated panel:
// left section = microphone model (source Shure SM7B), right section =
// studio room simulation with Dry/Wet. Bronze worn metal, engraved labels,
// raised sections, 3D knobs drawn under invisible rotary sliders.
namespace
{
const int knobPos[5][2] = { {125,360}, {265,360}, {405,360}, {545,360}, {862,395} };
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
        box->setVisible (false);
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
    float scaleF = (float) getWidth() / 1100.0f;
    auto SB = [scaleF] (juce::Rectangle<int> r) { return juce::Rectangle<float> (r.getX()*scaleF, r.getY()*scaleF, r.getWidth()*scaleF, r.getHeight()*scaleF).toNearestInt(); };
    modelBox.setBounds (SB (juce::Rectangle<int> (70, 178, 430, 44)));
    roomBox.setBounds (SB (juce::Rectangle<int> (695, 178, 250, 44)));
    roomOnBtn.setBounds (SB (juce::Rectangle<int> (958, 178, 74, 44)));
    inBtn.setBounds (SB (juce::Rectangle<int> (1028, 24, 56, 30)));
    for (int i = 0; i < 5; ++i)
        knobs[(size_t) i]->slider.setBounds (SB (juce::Rectangle<int> (knobPos[i][0] - knobR[i] - 8,
                                             knobPos[i][1] - knobR[i] - 8,
                                             (knobR[i] + 8) * 2, (knobR[i] + 8) * 2)));
}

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

void InnocenziMicModellerEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 1100.0f));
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


    // rotating caps + clickable mic/room drawings
    for (int i = 0; i < 5; ++i)
    {
        double norm = knobs[(size_t) i]->slider.valueToProportionOfLength (
            knobs[(size_t) i]->slider.getValue());
        float ang = juce::MathConstants<float>::pi * 0.75f
                  + (float) norm * juce::MathConstants<float>::pi * 1.5f;
        float cx = (float) knobPos[i][0], cy = (float) knobPos[i][1];
        float r = (float) knobR[i];
        drawRotatingCap (g, cx, cy, r, norm, juce::Colour (0xff2c2418), juce::Colour (0xffffb84d));
    }

    // clickable microphone drawings: 17 cells across the top
    int selModel = (int) *processor.apvts.getRawParameterValue ("model");
    static const char* shortNames[17] = { "SM7B","U87","U47","U67","C414","C12","251","C800G","NT1","AT4040","SM57","SM58","MD421","RE20","R121","4038","77DX" };
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    for (int i = 0; i < 17; ++i)
    {
        float x = 28.0f + i * 61.5f;
        if (i == selModel)
        {
            g.setColour (juce::Colour (0xffffb84d).withAlpha (0.28f));
            g.fillRoundedRectangle (x, 36, 58, 132, 8);
            g.setColour (juce::Colour (0xffffb84d));
            g.drawRoundedRectangle (x, 36, 58, 132, 8, 2.5f);
        }
        g.setColour (i == selModel ? juce::Colour (0xffffd28a) : juce::Colour (0xfff2e6d0));
        g.drawText (shortNames[i], (int) x - 4, 172, 66, 18, juce::Justification::centred);
    }
    // clickable room drawings: 3 cells right side
    int selRoom = (int) *processor.apvts.getRawParameterValue ("room");
    bool roomOn = *processor.apvts.getRawParameterValue ("roomOn") > 0.5f;
    static const char* roomNames[3] = { "Sunset", "Abbey Rd", "Sound City" };
    for (int i = 0; i < 3; ++i)
    {
        float x = 700.0f + i * 122.0f;
        if (roomOn && i == selRoom)
        {
            g.setColour (juce::Colour (0xffffb84d).withAlpha (0.28f));
            g.fillRoundedRectangle (x, 215, 114, 92, 8);
            g.setColour (juce::Colour (0xffffb84d));
            g.drawRoundedRectangle (x, 215, 114, 92, 8, 2.5f);
        }
        g.setColour (juce::Colour (0xfff2e6d0));
        g.drawText (roomNames[i], (int) x, 310, 114, 18, juce::Justification::centred);
    }
    g.setFont (juce::Font (19.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffffb84d));
    g.drawText (InnocenziMicModellerProcessor::modelName (selModel), 60, 205, 420, 26,
                juce::Justification::centredLeft);
}

void InnocenziMicModellerEditor::mouseDown (const juce::MouseEvent& e)
{
    auto pos = e.getPosition().toFloat()
                   / ((float) getWidth() / 1100.0f);
    // microphone drawings row
    if (pos.y >= 30 && pos.y <= 195 && pos.x >= 20 && pos.x <= 1080)
    {
        int idx = juce::jlimit (0, 16, (int) ((pos.x - 28.0f) / 61.5f));
        if (auto* param = processor.apvts.getParameter ("model"))
            param->setValueNotifyingHost (param->convertTo0to1 ((float) idx));
        repaint();
        return;
    }
    // room drawings
    if (pos.y >= 210 && pos.y <= 335 && pos.x >= 695 && pos.x <= 1075)
    {
        int idx = juce::jlimit (0, 2, (int) ((pos.x - 700.0f) / 122.0f));
        if (auto* param = processor.apvts.getParameter ("room"))
            param->setValueNotifyingHost (param->convertTo0to1 ((float) idx));
        if (auto* on = processor.apvts.getParameter ("roomOn"))
            on->setValueNotifyingHost (1.0f);
        repaint();
        return;
    }
    AudioProcessorEditor::mouseDown (e);
}

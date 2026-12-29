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


static void drawEngraved (juce::Graphics& g, const juce::String& text,
                          juce::Rectangle<int> area, juce::Colour colour,
                          juce::Justification just = juce::Justification::centred)
{
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawText (text, area.translated (0, 1), just);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawText (text, area.translated (0, -1), just);
    g.setColour (colour);
    g.drawText (text, area, just);
}

void InnocenziMicModellerEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 1100.0f));
    juce::ColourGradient panel (juce::Colour (0xff4a3826), 0, 0,
                                juce::Colour (0xff241a10), 0, 475, false);
    g.setGradientFill (panel);
    g.fillRect (0, 0, 1100, 475);
    juce::Random rng (4);
    for (int i = 0; i < 700; ++i)
    {
        float x = rng.nextFloat() * 1100, y = rng.nextFloat() * 475;
        g.setColour (juce::Colours::white.withAlpha (0.012f + rng.nextFloat() * 0.035f));
        g.drawLine (x, y, x + 30 + rng.nextFloat() * 180, y, 1.0f);
    }
    g.setColour (juce::Colour (0xffe6d2b4).withAlpha (0.55f));
    g.drawRoundedRectangle (6, 6, 1088, 463, 16, 3);
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 30.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xfff5eee2));
    g.drawText ("INNOCENZI MIC MODELLER", 36, 8, 520, 30, juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 15.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffffb84d));
    g.drawText ("sorgente Shure SM7B - clicca il microfono", 700, 12, 370, 24,
                juce::Justification::centredRight);
    // clickable microphone drawings
    int selModel = (int) *processor.apvts.getRawParameterValue ("model");
    static const char* shortNames[17] = { "SM7B","U87","U47","U67","C414","C12","251","C800G","NT1","AT4040","SM57","SM58","MD421","RE20","R121","4038","77DX" };
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 12.0f, juce::Font::bold));
    for (int i = 0; i < 17; ++i)
    {
        float x = 28.0f + i * 61.5f;
        bool sel = i == selModel;
        g.setColour (sel ? juce::Colour (0xffffb84d).withAlpha (0.30f)
                         : juce::Colours::white.withAlpha (0.06f));
        g.fillRoundedRectangle (x, 44, 58, 124, 8);
        g.setColour (sel ? juce::Colour (0xffffb84d) : juce::Colour (0xffe6d2b4).withAlpha (0.4f));
        g.drawRoundedRectangle (x, 44, 58, 124, 8, sel ? 2.5f : 1.2f);
        // drawn microphone: capsule, body, stand
        float cx = x + 29;
        juce::Colour ink = sel ? juce::Colour (0xffffd28a) : juce::Colour (0xfff2e6d0);
        g.setColour (ink);
        g.fillRoundedRectangle (cx - 11, 58, 22, 44, 10);
        g.setColour (juce::Colour (0xff241a10));
        for (int l = 0; l < 4; ++l)
            g.drawLine (cx - 9, 68 + l * 9.0f, cx + 9, 68 + l * 9.0f, 2.0f);
        g.setColour (ink);
        g.fillRect (cx - 6, 102, 12, 34);
        g.drawLine (cx, 136, cx, 150, 3.0f);
        g.drawLine (cx - 14, 152, cx + 14, 152, 3.0f);
        g.drawText (shortNames[i], (int) x - 4, 172, 66, 18, juce::Justification::centred);
    }
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 20.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffffb84d));
    g.drawText (InnocenziMicModellerProcessor::modelName (selModel), 36, 200, 460, 28,
                juce::Justification::centredLeft);
    // clickable room drawings
    int selRoom = (int) *processor.apvts.getRawParameterValue ("room");
    bool roomOn = *processor.apvts.getRawParameterValue ("roomOn") > 0.5f
               || *processor.apvts.getRawParameterValue ("dryWet") > 0.5f;
    static const char* roomNames[3] = { "Sunset Sound", "Abbey Road", "Sound City" };
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 14.0f, juce::Font::bold));
    for (int i = 0; i < 3; ++i)
    {
        float x = 700.0f + i * 122.0f;
        bool sel = roomOn && i == selRoom;
        g.setColour (sel ? juce::Colour (0xffffb84d).withAlpha (0.30f)
                         : juce::Colours::white.withAlpha (0.06f));
        g.fillRoundedRectangle (x, 215, 114, 92, 8);
        g.setColour (sel ? juce::Colour (0xffffb84d) : juce::Colour (0xffe6d2b4).withAlpha (0.4f));
        g.drawRoundedRectangle (x, 215, 114, 92, 8, sel ? 2.5f : 1.2f);
        // drawn room: walls, speaker, mic
        float cx = x + 57;
        g.setColour (juce::Colour (0xfff2e6d0));
        g.drawRect (cx - 38, 232, 76, 48, 2.5f);
        g.fillEllipse (cx - 30, 248, 16, 16);
        g.fillRoundedRectangle (cx + 20, 240, 10, 22, 5);
        g.drawLine (cx - 14, 256, cx + 18, 248, 1.5f);
        g.drawLine (cx - 14, 262, cx + 18, 258, 1.5f);
        g.drawText (roomNames[i], (int) x, 284, 114, 20, juce::Justification::centred);
    }
    // aligned rotating knobs
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 16.0f, juce::Font::bold));
    for (int i = 0; i < 5; ++i)
    {
        double norm = knobs[(size_t) i]->slider.valueToProportionOfLength (
            knobs[(size_t) i]->slider.getValue());
        drawRotatingCap (g, (float) knobPos[i][0], (float) knobPos[i][1],
                         (float) knobR[i], norm, juce::Colour (0xff2c2418),
                         juce::Colour (0xffffb84d));
        g.setColour (juce::Colour (0xfff2e6d0));
        g.drawText (knobLabels[i], knobPos[i][0] - 70, knobPos[i][1] + knobR[i] + 10,
                    140, 20, juce::Justification::centred);
    }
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

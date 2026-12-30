#include "PluginEditor.h"
#include "Panel.h"
#include <cmath>

// Innocenzi Mic Modeller: microphone modelling only (source Shure SM7B).
// Bronze worn panel, flat italic lettering, flat knobs under invisible
// rotary sliders. Click a microphone drawing to select the model.
namespace
{
const int knobPos[4][2] = { {200,355}, {433,355}, {667,355}, {900,355} };
const int knobR[4] = { 52, 52, 52, 52 };
const char* knobLabels[4] = { "AMOUNT", "PROXIMITY", "AIR", "OUTPUT" };

} // namespace

InnocenziMicModellerEditor::InnocenziMicModellerEditor (InnocenziMicModellerProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    for (int i = 0; i < InnocenziMicModellerProcessor::numModels(); ++i)
        modelBox.addItem (InnocenziMicModellerProcessor::modelName (i), i + 1);
    for (auto* box : { &modelBox })
    {
        box->setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff181109));
        box->setColour (juce::ComboBox::textColourId, juce::Colour (0xffffb84d));
        box->setColour (juce::ComboBox::outlineColourId, juce::Colour (0xffffb84d));
        box->setVisible (false);
        addAndMakeVisible (*box);
    }
    modelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.apvts, "model", modelBox);

    for (auto* id : { "amount", "proximity", "air", "output" })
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
    for (auto* b : { &inBtn })
    {
        b->setColour (juce::ToggleButton::textColourId, juce::Colours::white);
        b->setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffff9620));
        addAndMakeVisible (*b);
    }
    inAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "in", inBtn);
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
    inBtn.setBounds (SB (juce::Rectangle<int> (1028, 24, 56, 30)));
    for (int i = 0; i < 4; ++i)
        knobs[(size_t) i]->slider.setBounds (SB (juce::Rectangle<int> (knobPos[i][0] - knobR[i] - 8,
                                             knobPos[i][1] - knobR[i] - 8,
                                             (knobR[i] + 8) * 2, (knobR[i] + 8) * 2)));
}

static void drawRotatingCap (juce::Graphics& g, float cx, float cy, float r, double norm,
                             juce::Colour body, juce::Colour pointerColour)
{
    // Flat knob: solid disc, tick ring, pointer line. No extrusion,
    // no drop shadow, no dome shading.
    float ang = juce::MathConstants<float>::pi * 0.75f
              + (float) norm * juce::MathConstants<float>::pi * 1.5f;
    g.setColour (body);
    g.fillEllipse (cx - r, cy - r, r * 2, r * 2);
    g.setColour (body.brighter (0.35f));
    g.drawEllipse (cx - r, cy - r, r * 2, r * 2, 2.0f);
    for (int i = 0; i < 36; ++i)
    {
        float a = ang + i * juce::MathConstants<float>::twoPi / 36.0f;
        g.setColour (body.brighter (0.5f).withAlpha (0.8f));
        g.drawLine (cx + (r - 4) * std::cos (a), cy + (r - 4) * std::sin (a),
                    cx + r * std::cos (a), cy + r * std::sin (a), 2.0f);
    }
    g.setColour (pointerColour);
    g.drawLine (cx, cy, cx + (r - 7) * std::cos (ang), cy + (r - 7) * std::sin (ang), 6.0f);
    g.setColour (body.darker (0.7f));
    g.fillEllipse (cx - 5, cy - 5, 10, 10);
}


// Flat italic lettering: single pass, no extrusion/shadow layers.
static void drawEngraved (juce::Graphics& g, const juce::String& text,
                          juce::Rectangle<int> area, juce::Colour colour,
                          juce::Justification just = juce::Justification::centred)
{
    g.setColour (colour);
    g.drawText (text, area, just);
}

void InnocenziMicModellerEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 1100.0f));
    g.setColour (juce::Colour (0xff4a3826));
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
    g.setFont (juce::Font (30.0f, juce::Font::bold | juce::Font::italic));
    g.setColour (juce::Colour (0xfff5eee2));
    g.drawText ("INNOCENZI MIC MODELLER", 36, 8, 520, 30, juce::Justification::centredLeft);
    g.setFont (juce::Font (15.0f, juce::Font::bold | juce::Font::italic));
    g.setColour (juce::Colour (0xffffb84d));
    g.drawText ("sorgente Shure SM7B - clicca il microfono", 700, 12, 370, 24,
                juce::Justification::centredRight);
    // clickable microphone drawings
    int selModel = (int) *processor.apvts.getRawParameterValue ("model");
    static const char* shortNames[17] = { "SM7B","U87","U47","U67","C414","C12","251","C800G","NT1","AT4040","SM57","SM58","MD421","RE20","R121","4038","77DX" };
    g.setFont (juce::Font (12.0f, juce::Font::bold | juce::Font::italic));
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
        g.fillRect (juce::Rectangle<float> (cx - 6, 102, 12, 34));
        g.drawLine (cx, 136, cx, 150, 3.0f);
        g.drawLine (cx - 14, 152, cx + 14, 152, 3.0f);
        g.drawText (shortNames[i], (int) x - 4, 172, 66, 18, juce::Justification::centred);
    }
    g.setFont (juce::Font (20.0f, juce::Font::bold | juce::Font::italic));
    g.setColour (juce::Colour (0xffffb84d));
    g.drawText (InnocenziMicModellerProcessor::modelName (selModel), 36, 205, 1028, 30,
                juce::Justification::centred);
    // aligned flat knobs
    g.setFont (juce::Font (16.0f, juce::Font::bold | juce::Font::italic));
    for (int i = 0; i < 4; ++i)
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
    AudioProcessorEditor::mouseDown (e);
}

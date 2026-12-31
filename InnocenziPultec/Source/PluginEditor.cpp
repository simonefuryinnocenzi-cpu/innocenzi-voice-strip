#include "PluginEditor.h"
#include "KnobPhoto.h"
#include <cmath>

// Innocenzi Pultec: cream EQP-1A style panel, photographic knobs centred
// in their sections, flat italic lettering, no 3D. Design size 1200x520,
// zoom 40%-200% with fixed aspect ratio, opens at 80%.
namespace
{
struct KnobDef
{
    const char* id;
    int cx, cy, r;
    const char* label;
    const char* scale[7];
    int scaleCount;
};
const KnobDef knobDefs[10] = {
    { "lowFreq",       140, 202, 40, "CPS",       { "20", "30", "60", "100" }, 4 },
    { "lowBoost",      140, 388, 54, "BOOST",     {}, 0 },
    { "lowAtten",      318, 388, 54, "ATTEN",     {}, 0 },
    { "highFreq",      540, 202, 40, "KCS",       { "3", "4", "5", "8", "10", "12", "16" }, 7 },
    { "highBoost",     540, 388, 54, "BOOST",     {}, 0 },
    { "bandwidth",     718, 388, 54, "BANDWIDTH", {}, 0 },
    { "highAttenFreq", 905, 202, 40, "KCS",       { "5", "10", "20" }, 3 },
    { "highAtten",     905, 388, 54, "ATTEN",     {}, 0 },
    { "drive",         1085, 202, 40, "DRIVE",    {}, 0 },
    { "output",        1085, 388, 54, "OUTPUT",   {}, 0 },
};
const juce::Colour ink { 0xff342e24 };
const juce::Colour panel { 0xffd8d0bc };
} // namespace

InnocenziPultecEditor::InnocenziPultecEditor (InnocenziPultecProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    juce::MemoryOutputStream mos;
    if (juce::Base64::convertFromBase64 (mos, knobPhotoBase64))
        knobImage = juce::ImageFileFormat::loadFrom (mos.getMemoryBlock().getData(),
                                                     mos.getMemoryBlock().getSize());

    for (auto& def : knobDefs)
    {
        auto k = std::make_unique<Knob>();
        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k->slider.setAlpha (0.0f);
        addAndMakeVisible (k->slider);
        k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, def.id, k->slider);
        knobs.push_back (std::move (k));
    }
    inBtn.setAlpha (0.0f);
    addAndMakeVisible (inBtn);
    inAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, "in", inBtn);

    setResizable (true, true);
    setResizeLimits (480, 208, 2400, 1040); // zoom 40% - 200%
    getConstrainer()->setFixedAspectRatio (1200.0 / 520.0);
    setSize (960, 416); // opens at 80%
    startTimerHz (20);
}

InnocenziPultecEditor::~InnocenziPultecEditor() {}

void InnocenziPultecEditor::resized()
{
    float scaleF = (float) getWidth() / 1200.0f;
    auto SB = [scaleF] (juce::Rectangle<int> r)
    {
        return juce::Rectangle<float> (r.getX() * scaleF, r.getY() * scaleF,
                                       r.getWidth() * scaleF, r.getHeight() * scaleF)
            .toNearestInt();
    };
    for (int i = 0; i < 10; ++i)
    {
        auto& def = knobDefs[i];
        knobs[(size_t) i]->slider.setBounds (
            SB (juce::Rectangle<int> (def.cx - def.r - 8, def.cy - def.r - 8,
                                      (def.r + 8) * 2, (def.r + 8) * 2)));
    }
    inBtn.setBounds (SB (juce::Rectangle<int> (1028, 30, 70, 44)));
}

void InnocenziPultecEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 1200.0f));
    g.setColour (panel);
    g.fillRect (0, 0, 1200, 520);

    // flat wear: faint horizontal grain + speckles
    juce::Random rng (7);
    for (int i = 0; i < 700; ++i)
    {
        float x = rng.nextFloat() * 1200, y = rng.nextFloat() * 520;
        g.setColour (juce::Colours::white.withAlpha (0.02f + rng.nextFloat() * 0.05f));
        g.drawLine (x, y, x + 30 + rng.nextFloat() * 160, y, 1.0f);
    }
    for (int i = 0; i < 350; ++i)
    {
        g.setColour (juce::Colour (0xff5a503c).withAlpha (0.05f + rng.nextFloat() * 0.12f));
        g.fillRect (rng.nextFloat() * 1200, rng.nextFloat() * 520, 1.6f, 1.6f);
    }

    g.setColour (juce::Colour (0xff786e58));
    g.drawRoundedRectangle (6, 6, 1188, 508, 14, 3);
    const int screws[4][2] = { { 28, 28 }, { 1172, 28 }, { 28, 492 }, { 1172, 492 } };
    for (auto& screw : screws)
    {
        int cx = screw[0], cy = screw[1];
    {
        g.setColour (juce::Colour (0xff968e7a));
        g.fillEllipse ((float) cx - 11, (float) cy - 11, 22, 22);
        g.setColour (juce::Colour (0xff5a5240));
        g.drawEllipse ((float) cx - 11, (float) cy - 11, 22, 22, 2.0f);
        g.drawLine ((float) cx - 7, (float) cy, (float) cx + 7, (float) cy, 3.0f);
    }
    }
    g.setColour (juce::Colour (0xff8c8269).withAlpha (0.65f));
    g.drawLine (405, 92, 405, 496, 2.0f);
    g.drawLine (810, 92, 810, 496, 2.0f);

    // flat italic lettering, single pass
    g.setColour (ink);
    g.setFont (juce::Font (44.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("Innocenzi", juce::Rectangle<int> (40, 28, 300, 50), juce::Justification::centredLeft);
    g.setFont (juce::Font (34.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("PULTEC  EQP-1A", juce::Rectangle<int> (420, 30, 360, 46), juce::Justification::centred);
    g.setFont (juce::Font (25.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("LOW FREQUENCY", juce::Rectangle<int> (62, 96, 320, 34), juce::Justification::centred);
    g.drawText ("HIGH FREQUENCY", juce::Rectangle<int> (447, 96, 320, 34), juce::Justification::centred);
    g.drawText ("HIGH ATTEN \xc2\xb7 OUTPUT", juce::Rectangle<int> (820, 96, 350, 34), juce::Justification::centred);

    // IN switch + lamp
    bool inOn = *processor.apvts.getRawParameterValue ("in") > 0.5f;
    g.setColour (juce::Colour (0xff3c362c));
    g.fillRoundedRectangle (1032, 34, 60, 36, 8);
    g.setColour (inOn ? juce::Colour (0xfff0ebdc) : juce::Colour (0xff8c8474));
    g.setFont (juce::Font (22.0f, juce::Font::bold));
    g.drawText ("IN", juce::Rectangle<int> (1032, 34, 60, 36), juce::Justification::centred);
    g.setColour (inOn ? juce::Colour (0xffc8281e) : juce::Colour (0xff6e4a44));
    g.fillEllipse (1112, 38, 28, 28);
    g.setColour (juce::Colour (0xff786050));
    g.drawEllipse (1112, 38, 28, 28, 2.0f);

    // knobs
    for (int i = 0; i < 10; ++i)
    {
        auto& def = knobDefs[i];
        float cx = (float) def.cx, cy = (float) def.cy, r = (float) def.r;
        double norm = knobs[(size_t) i]->slider.valueToProportionOfLength (
            knobs[(size_t) i]->slider.getValue());

        // seat
        g.setColour (juce::Colour (0xffc4baa2));
        g.fillEllipse (cx - r - 7, cy - r - 7, (r + 7) * 2, (r + 7) * 2);
        g.setColour (juce::Colour (0xff827860));
        g.drawEllipse (cx - r - 7, cy - r - 7, (r + 7) * 2, (r + 7) * 2, 2.0f);

        // scale ticks + labels, centred on the knob
        g.setColour (ink);
        g.setFont (juce::Font (19.0f));
        int ticks = def.scaleCount > 0 ? def.scaleCount : 11;
        for (int t = 0; t < ticks; ++t)
        {
            double frac = ticks > 1 ? (double) t / (ticks - 1) : 0.5;
            float a = juce::MathConstants<float>::pi * (-1.25f + 1.5f * (float) frac);
            g.drawLine (cx + (r + 10) * std::cos (a), cy + (r + 10) * std::sin (a),
                        cx + (r + 17) * std::cos (a), cy + (r + 17) * std::sin (a), 2.0f);
            const char* label = nullptr;
            if (def.scaleCount > 0) label = def.scale[t];
            else if (t == 0) label = "0";
            else if (t == 10) label = "10";
            if (label != nullptr)
                g.drawText (label,
                            juce::Rectangle<float> (cx + (r + 30) * std::cos (a) - 22,
                                                    cy + (r + 30) * std::sin (a) - 11, 44, 22),
                            juce::Justification::centred);
        }

        // photographic knob sprite, rotated about its exact centre
        if (knobImage.isValid())
        {
            float s = (r * 2) / (float) knobImage.getWidth();
            float ang = juce::MathConstants<float>::pi * (-0.75f + 1.5f * (float) norm);
            auto t = juce::AffineTransform::scale (s, s)
                         .translated (cx - r, cy - r)
                         .followedBy (juce::AffineTransform::rotation (ang, cx, cy));
            g.drawImageTransformed (knobImage, t);
        }
        else
        {
            g.setColour (juce::Colour (0xff1c1c1e));
            g.fillEllipse (cx - r, cy - r, r * 2, r * 2);
        }
        // white pointer line, aligned with the sprite rotation
        float a = juce::MathConstants<float>::pi * (-1.25f + 1.5f * (float) norm);
        g.setColour (juce::Colour (0xfff5f2eb));
        g.drawLine (cx + 10 * std::cos (a), cy + 10 * std::sin (a),
                    cx + (r - 8) * std::cos (a), cy + (r - 8) * std::sin (a), 6.0f);

        g.setColour (ink);
        g.setFont (juce::Font (23.0f, juce::Font::bold | juce::Font::italic));
        g.drawText (def.label,
                    juce::Rectangle<float> (cx - 90, cy + r + 22, 180, 26),
                    juce::Justification::centred);
    }
}

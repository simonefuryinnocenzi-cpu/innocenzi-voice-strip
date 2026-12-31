#include "PluginEditor.h"
#include "KnobPhoto.h"
#include "PanelSlate.h"
#include <cmath>

// Innocenzi Pultec, MixWave-style interface: black top strip with
// INPUT/OUTPUT, slate-blue hyperrealistic empty shell, original EQP-1A
// layout (BOOST/ATTEN big knobs, CPS/KCS selectors, BANDWIDTH, ATTEN SEL),
// photographic knobs centred and rotating on their exact axis, flat
// italic lettering, no 3D. Design 1200x560, zoom 40%-200%, opens at 80%.
namespace
{
struct KnobDef
{
    const char* id;
    int cx, cy, r;
    const char* label;
    const char* scale[7];
    int scaleCount;
    bool labelAbove;
    bool numbers;
};
const KnobDef knobDefs[10] = {
    { "drive",         120,  88, 34, "INPUT",     {}, 0, true,  true },
    { "output",        1080, 88, 34, "OUTPUT",    {}, 0, true,  true },
    { "lowBoost",      200, 278, 54, "BOOST",     {}, 0, false, true },
    { "lowAtten",      420, 278, 54, "ATTEN",     {}, 0, false, true },
    { "highBoost",     760, 278, 54, "BOOST",     {}, 0, false, true },
    { "highAtten",     980, 278, 54, "ATTEN",     {}, 0, false, true },
    { "lowFreq",       200, 452, 38, "CPS",       { "20", "30", "60", "100" }, 4, false, true },
    { "highFreq",      700, 452, 38, "KCS",       { "3", "4", "5", "8", "10", "12", "16" }, 7, false, true },
    { "bandwidth",     890, 452, 44, "BANDWIDTH", {}, 0, false, false },
    { "highAttenFreq", 1080, 452, 38, "ATTEN SEL", { "5", "10", "20" }, 3, false, true },
};
const juce::Colour ink { 0xffeef0f2 };
} // namespace

InnocenziPultecEditor::InnocenziPultecEditor (InnocenziPultecProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    auto loadBase64 = [] (const char* b64)
    {
        juce::MemoryOutputStream mos;
        if (juce::Base64::convertFromBase64 (mos, b64))
            return juce::ImageFileFormat::loadFrom (mos.getMemoryBlock().getData(),
                                                    mos.getMemoryBlock().getSize());
        return juce::Image();
    };
    knobImage = loadBase64 (knobPhotoBase64);
    panelImage = loadBase64 (panelSlateBase64);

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
    setResizeLimits (480, 224, 2400, 1120); // zoom 40% - 200%
    getConstrainer()->setFixedAspectRatio (1200.0 / 560.0);
    setSize (960, 448); // opens at 80%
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
    inBtn.setBounds (SB (juce::Rectangle<int> (382, 420, 76, 46)));
}

void InnocenziPultecEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 1200.0f));
    if (panelImage.isValid())
        g.drawImage (panelImage, juce::Rectangle<float> (0, 0, 1200, 560));
    else
    {
        g.setColour (juce::Colour (0xff4a5a68));
        g.fillRect (0, 0, 1200, 560);
        g.setColour (juce::Colour (0xff14181c));
        g.fillRect (0, 0, 1200, 140);
    }

    const int screws[4][2] = { { 26, 26 }, { 1174, 26 }, { 26, 534 }, { 1174, 534 } };
    for (auto& screw : screws)
    {
        int cx = screw[0], cy = screw[1];
        g.setColour (juce::Colour (0xff787e84));
        g.fillEllipse ((float) cx - 10, (float) cy - 10, 20, 20);
        g.setColour (juce::Colour (0xff3c4046));
        g.drawEllipse ((float) cx - 10, (float) cy - 10, 20, 20, 2.0f);
        g.drawLine ((float) cx - 6, (float) cy, (float) cx + 6, (float) cy, 3.0f);
    }
    g.setColour (ink.withAlpha (0.35f));
    g.drawLine (600, 150, 600, 538, 2.0f);

    // flat italic lettering, single pass
    g.setColour (ink);
    g.setFont (juce::Font (40.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("Innocenzi", juce::Rectangle<int> (400, 34, 400, 48), juce::Justification::centred);
    g.setFont (juce::Font (19.0f));
    g.setColour (juce::Colour (0xffc8ced4));
    g.drawText ("PULTEC EQP-1A \xc2\xb7 PROGRAM EQUALIZER",
                juce::Rectangle<int> (350, 88, 500, 28), juce::Justification::centred);
    g.setColour (ink);
    g.setFont (juce::Font (26.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("LOW FREQUENCY", juce::Rectangle<int> (130, 150, 360, 34), juce::Justification::centred);
    g.drawText ("HIGH FREQUENCY", juce::Rectangle<int> (710, 150, 360, 34), juce::Justification::centred);

    // IN switch + power lamp
    bool inOn = *processor.apvts.getRawParameterValue ("in") > 0.5f;
    g.setColour (juce::Colour (0xff181c22));
    g.fillRoundedRectangle (386, 424, 68, 38, 8);
    g.setColour (inOn ? ink : juce::Colour (0xff8c949c));
    g.setFont (juce::Font (22.0f, juce::Font::bold));
    g.drawText ("IN", juce::Rectangle<int> (386, 424, 68, 38), juce::Justification::centred);
    g.setColour (inOn ? juce::Colour (0xffcd2a20) : juce::Colour (0xff5e403c));
    g.fillEllipse (406, 472, 28, 28);
    g.setColour (juce::Colour (0xff5a3c34));
    g.drawEllipse (406, 472, 28, 28, 2.0f);
    g.setColour (ink);
    g.setFont (juce::Font (20.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("POWER", juce::Rectangle<int> (360, 508, 120, 26), juce::Justification::centred);

    // bandwidth ends
    g.setFont (juce::Font (15.0f));
    g.setColour (juce::Colour (0xffcdd3d9));
    g.drawText ("SHARP", juce::Rectangle<int> (890 - 84 - 34, 452 - 11, 68, 22), juce::Justification::centred);
    g.drawText ("BROAD", juce::Rectangle<int> (890 + 84 - 34, 452 - 11, 68, 22), juce::Justification::centred);

    // knobs: photographic sprite rotated about its exact centre,
    // white pointer aligned with the rotation, slider bounds centred
    // on the same point so drag and drawing can never drift apart.
    for (int i = 0; i < 10; ++i)
    {
        auto& def = knobDefs[i];
        float cx = (float) def.cx, cy = (float) def.cy, r = (float) def.r;
        double norm = knobs[(size_t) i]->slider.valueToProportionOfLength (
            knobs[(size_t) i]->slider.getValue());

        g.setColour (juce::Colour (0xff343e48).withAlpha (0.65f));
        g.fillEllipse (cx - r - 6, cy - r - 6, (r + 6) * 2, (r + 6) * 2);
        g.setColour (juce::Colour (0xff1e242c));
        g.drawEllipse (cx - r - 6, cy - r - 6, (r + 6) * 2, (r + 6) * 2, 2.0f);

        g.setColour (ink);
        g.setFont (juce::Font (18.0f));
        int ticks = def.scaleCount > 0 ? def.scaleCount : 11;
        for (int t = 0; t < ticks; ++t)
        {
            double frac = ticks > 1 ? (double) t / (ticks - 1) : 0.5;
            float a = juce::MathConstants<float>::pi * (-1.25f + 1.5f * (float) frac);
            g.drawLine (cx + (r + 9) * std::cos (a), cy + (r + 9) * std::sin (a),
                        cx + (r + 16) * std::cos (a), cy + (r + 16) * std::sin (a), 2.0f);
            const char* label = nullptr;
            if (def.scaleCount > 0) label = def.scale[t];
            else if (def.numbers && t == 0) label = "0";
            else if (def.numbers && t == 10) label = "10";
            if (label != nullptr)
                g.drawText (label,
                            juce::Rectangle<float> (cx + (r + 28) * std::cos (a) - 22,
                                                    cy + (r + 28) * std::sin (a) - 11, 44, 22),
                            juce::Justification::centred);
        }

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
        float a = juce::MathConstants<float>::pi * (-1.25f + 1.5f * (float) norm);
        g.setColour (juce::Colour (0xfff5f6f8));
        g.drawLine (cx + 9 * std::cos (a), cy + 9 * std::sin (a),
                    cx + (r - 7) * std::cos (a), cy + (r - 7) * std::sin (a), 6.0f);

        g.setColour (ink);
        g.setFont (juce::Font (22.0f, juce::Font::bold | juce::Font::italic));
        float ly = def.labelAbove ? cy - r - 42 : cy + r + 20;
        g.drawText (def.label, juce::Rectangle<float> (cx - 90, ly, 180, 26),
                    juce::Justification::centred);
    }
}

#include "PluginEditor.h"
#include "AlbumCover.h"
#include "EqWood.h"
#include "Purple1176.h"
#include "WhiteLa2a.h"
#include "BlueDeesser.h"
#include "RedSaturator.h"
#include "GoldLimiter.h"

StripLookAndFeel::StripLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, juce::Colour (0xffcccccc));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2a2e));
    setColour (juce::TextButton::textColourOffId, juce::Colours::white);
}

void StripLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b,
                                             const juce::Colour&, bool highlighted, bool down)
{
    auto bounds = b.getLocalBounds().toFloat().reduced (2.0f);
    if (! down)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (bounds.translated (0, 4.0f), 10.0f);
    }
    juce::ColourGradient grad (juce::Colour (0xff4a4038), bounds.getX(), bounds.getY(),
                               juce::Colour (0xff241c16), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (bounds.translated (0, down ? 3.0f : 0.0f), 10.0f);
    g.setColour (juce::Colour (0xffc9a86a));
    g.drawRoundedRectangle (bounds.translated (0, down ? 3.0f : 0.0f), 10.0f, 1.5f);
    if (highlighted)
    {
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.fillRoundedRectangle (bounds.translated (0, down ? 3.0f : 0.0f), 10.0f);
    }
}

void StripLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle,
                                         float rotaryEndAngle, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height)
                      .reduced (6.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    int section = (int) slider.getProperties().getWithDefault ("section", 0);
    int knobIdx = (int) slider.getProperties().getWithDefault ("knobIndex", 0);
    // Design system: low-chroma neutrals, one copper accent (saturator cap)
    juce::Colour cap = section == 3 ? juce::Colour (0xff3a6ea8)
                     : section >= 4 ? juce::Colour (0xffc0271d)
                     : (knobIdx % 4 == 3 ? juce::Colour (0xff2e2e30)
                                         : juce::Colour (0xffe8e2d4));

    if (section == 0)
    {
        // Neve-style coloured knobs from Simone's photo (EQ section):
        // silver skirt disc, coloured body, pointer fin with white line.
        static const juce::uint32 neveColours[] = { 0xff232a6b, 0xff7a1f2b,
                                                    0xff9a968f, 0xff1c1c1e };
        juce::Colour col (neveColours[knobIdx % 4]);
        for (int i = 0; i <= 20; ++i)
        {
            float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * (float) i / 20.0f;
            bool major = (i % 5 == 0);
            auto p1 = centre + juce::Point<float> (std::sin (a), -std::cos (a)) * (radius + 7.0f);
            auto p2 = centre + juce::Point<float> (std::sin (a), -std::cos (a)) * (radius + (major ? 13.0f : 10.0f));
            g.setColour (juce::Colours::white.withAlpha (major ? 0.80f : 0.45f));
            g.drawLine (juce::Line<float> (p1, p2), major ? 1.8f : 1.0f);
        }
        g.setColour (juce::Colours::black.withAlpha (0.60f));
        g.fillEllipse (centre.x - radius - 3.0f, centre.y - radius + 8.0f,
                       (radius + 3.0f) * 2, (radius + 3.0f) * 2);
        // silver skirt
        juce::ColourGradient skirt (juce::Colour (0xfff2f2f4), centre.x, centre.y - radius,
                                    juce::Colour (0xffb9b7b2), centre.x, centre.y + radius, false);
        g.setGradientFill (skirt);
        g.fillEllipse (centre.x - radius - 3.0f, centre.y - radius + 2.0f,
                       (radius + 3.0f) * 2, (radius + 3.0f) * 2);
        g.setColour (juce::Colour (0xff78787d));
        g.drawEllipse (centre.x - radius - 3.0f, centre.y - radius + 2.0f,
                       (radius + 3.0f) * 2, (radius + 3.0f) * 2, 1.0f);
        // coloured body
        float bodyR = radius * 0.86f;
        juce::ColourGradient body (col.brighter (0.45f), centre.x, centre.y - bodyR,
                                   col.darker (0.45f), centre.x, centre.y + bodyR, false);
        g.setGradientFill (body);
        g.fillEllipse (centre.x - bodyR, centre.y - bodyR - 4.0f, bodyR * 2, bodyR * 2);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (centre.x - bodyR, centre.y - bodyR - 4.0f, bodyR * 2, bodyR * 2, 1.2f);
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        g.fillEllipse (centre.x - bodyR * 0.72f, centre.y - bodyR * 0.95f,
                       bodyR * 1.27f, bodyR * 0.70f);
        // pointer fin
        juce::Path fin;
        fin.addRectangle (-6.0f, -radius - 2.0f, 12.0f, radius * 0.75f);
        fin.applyTransform (juce::AffineTransform::rotation (angle)
                                .translated (centre.x, centre.y - 4.0f));
        g.setGradientFill (body);
        g.fillPath (fin);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.strokePath (fin, juce::PathStrokeType (1.0f));
        // white pointer line on the fin
        auto dir = juce::Point<float> (std::sin (angle), -std::cos (angle));
        g.setColour (juce::Colours::white);
        g.drawLine (juce::Line<float> (centre + dir * (bodyR * 0.35f) + juce::Point<float> (0, -4.0f),
                                       centre + dir * (radius + 1.0f) + juce::Point<float> (0, -4.0f)), 2.6f);
        juce::Path arc;
        arc.addCentredArc (centre.x, centre.y, radius + 3.0f, radius + 3.0f, 0.0f,
                           rotaryStartAngle, angle, true);
        g.setColour (juce::Colour (0xffd9a566));
        g.strokePath (arc, juce::PathStrokeType (2.2f));
        return;
    }

    // --- SSL-style detailed knob: skirt, fluted body, coloured cap, scale ---
    // printed scale ticks around the knob
    for (int i = 0; i <= 20; ++i)
    {
        float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * (float) i / 20.0f;
        bool major = (i % 5 == 0);
        auto p1 = centre + juce::Point<float> (std::sin (a), -std::cos (a)) * (radius + 7.0f);
        auto p2 = centre + juce::Point<float> (std::sin (a), -std::cos (a)) * (radius + (major ? 13.0f : 10.0f));
        g.setColour ((section == 2 || section == 5) ? juce::Colour (0xff2a2a28).withAlpha (major ? 0.85f : 0.50f)
                                  : juce::Colours::white.withAlpha (major ? 0.75f : 0.40f));
        g.drawLine (juce::Line<float> (p1, p2), major ? 1.8f : 1.0f);
    }
    // drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (centre.x - radius + 2.0f, centre.y - radius + 6.0f, radius * 2, radius * 2);
    // metal skirt ring
    juce::ColourGradient skirt (juce::Colour (0xff9a9aa2), centre.x, centre.y - radius,
                                juce::Colour (0xff3c3c42), centre.x, centre.y + radius, false);
    g.setGradientFill (skirt);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2, radius * 2);
    // fluted grip edge
    for (int i = 0; i < 36; ++i)
    {
        float a = juce::MathConstants<float>::twoPi * (float) i / 36.0f;
        auto p1 = centre + juce::Point<float> (std::sin (a), -std::cos (a)) * (radius - 1.0f);
        auto p2 = centre + juce::Point<float> (std::sin (a), -std::cos (a)) * (radius * 0.82f);
        g.setColour (i % 2 == 0 ? juce::Colours::black.withAlpha (0.35f)
                                : juce::Colours::white.withAlpha (0.22f));
        g.drawLine (juce::Line<float> (p1, p2), 1.6f);
    }
    // body
    float bodyR = radius * 0.82f;
    juce::ColourGradient body (juce::Colour (0xff4c4c54), centre.x, centre.y - bodyR,
                               juce::Colour (0xff17171a), centre.x, centre.y + bodyR, false);
    g.setGradientFill (body);
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2, bodyR * 2);
    // coloured cap inset
    float capR = radius * 0.52f;
    juce::ColourGradient capGrad (cap.brighter (0.55f), centre.x, centre.y - capR,
                                  cap.darker (0.40f), centre.x, centre.y + capR, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2, capR * 2);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2, capR * 2, 1.2f);
    // dome highlight
    g.setColour (juce::Colours::white.withAlpha (0.30f));
    g.fillEllipse (centre.x - capR * 0.62f, centre.y - capR * 0.92f,
                   capR * 1.15f, capR * 0.58f);

    juce::Path arc;
    arc.addCentredArc (centre.x, centre.y, radius + 3.0f, radius + 3.0f, 0.0f,
                       rotaryStartAngle, angle, true);
    g.setColour (juce::Colour (0xffd9a566));
    g.strokePath (arc, juce::PathStrokeType (2.2f));

    juce::Path pointer;
    pointer.addRectangle (-1.8f, -radius + 2.0f, 3.6f, radius * 0.62f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle)
                                .translated (centre.x, centre.y));
    g.setColour (section == 3 ? juce::Colour (0xff2a4a2a) : juce::Colour (0xfff2e4c4));
    g.fillPath (pointer);
}

//==============================================================================
struct KnobDef { const char* id; const char* label; int section; };
static const KnobDef knobDefs[] = {
    { "input", "Input", 0 }, { "hpf", "High Pass", 0 },
    { "lowFreq", "Low Freq", 0 }, { "low", "Low", 0 },
    { "midFreq", "Mid Freq", 0 }, { "mid", "Mid", 0 },
    { "high", "High 12k", 0 }, { "drive", "Drive", 0 },
    { "fetIn", "Input", 1 }, { "fetAtt", "Attack", 1 },
    { "fetRel", "Release", 1 }, { "fetRatio", "Ratio", 1 },
    { "fetOut", "Output", 1 },
    { "laPeak", "Peak Reduction", 2 }, { "laGain", "Gain", 2 },
    { "laMode", "Mode", 2 },
    { "deess", "Amount", 3 }, { "deessFreq", "Freq", 3 },
    { "deessRange", "Range", 3 },
    { "satDrive", "Drive", 4 }, { "satTone", "Tone", 4 },
    { "satMix", "Mix", 4 },
    { "limIn", "Input", 5 }, { "ceiling", "Ceiling", 5 },
    { "limRel", "Release", 5 },
};
static const char* sectionNames[] = { "NEVE EQ", "1176", "LA-2A", "DE-ESSER", "SATURATOR", "LIMITER" };

InnocenziVoiceStripAudioProcessorEditor::InnocenziVoiceStripAudioProcessorEditor
    (InnocenziVoiceStripAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    int sectionCounters[6] = { 0, 0, 0, 0, 0, 0 };
    for (auto& def : knobDefs)
    {
        auto knob = std::make_unique<Knob>();
        knob->section = def.section;
        knob->slider.getProperties().set ("section", def.section);
        knob->slider.getProperties().set ("knobIndex", sectionCounters[def.section]++);
        knob->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
        knob->slider.setColour (juce::Slider::textBoxTextColourId,
                                def.(section == 2 || section == 5) ? juce::Colour (0xff2a2a28) : juce::Colours::white);
        knob->label.setText (def.label, juce::dontSendNotification);
        knob->label.setJustificationType (juce::Justification::centred);
        knob->label.setFont (juce::Font (13.0f, juce::Font::bold));
        knob->label.setColour (juce::Label::textColourId,
                               def.(section == 2 || section == 5) ? juce::Colour (0xff2a2a28) : juce::Colours::white);
        addAndMakeVisible (knob->slider);
        addAndMakeVisible (knob->label);
        knob->attachment = std::make_unique<
            juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, def.id, knob->slider);
        if (juce::String (def.id) == "fetRatio")
            knob->slider.textFromValueFunction = [] (double v)
            {
                static const char* names[] = { "4:1", "8:1", "12:1", "20:1", "ALL" };
                return juce::String (names[juce::jlimit (0, 4, (int) v)]);
            };
        if (juce::String (def.id) == "laMode")
            knob->slider.textFromValueFunction = [] (double v)
            { return juce::String (v < 0.5 ? "Compress" : "Limit"); };
        knobs.push_back (std::move (knob));
    }
    for (auto* b : { &presetClean, &presetGrunge, &presetIntimate })
        addAndMakeVisible (b);
    presetClean.onClick    = [this] { applyPreset (0); };
    presetGrunge.onClick   = [this] { applyPreset (1); };
    presetIntimate.onClick = [this] { applyPreset (2); };

    setSize (1420, 660);
    startTimerHz (20);
}

InnocenziVoiceStripAudioProcessorEditor::~InnocenziVoiceStripAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void InnocenziVoiceStripAudioProcessorEditor::applyPreset (int index)
{
    struct V { const char* id; float value; };
    static const V clean[] = {
        {"input",0},{"hpf",70},{"low",0},{"mid",-1},{"high",2},{"drive",10},
        {"fetIn",0},{"fetAtt",0.3f},{"fetRel",250},{"fetRatio",0},{"fetOut",0},
        {"laPeak",35},{"laGain",10},{"laMode",0},
        {"deess",40},{"deessRange",8},{"satDrive",12},{"satTone",0},{"satMix",70},{"limIn",0},{"ceiling",-0.3f}};
    static const V grunge[] = {
        {"input",2},{"hpf",90},{"low",2},{"midFreq",3200},{"mid",3},{"high",3},{"drive",55},
        {"fetIn",8},{"fetAtt",0.08f},{"fetRel",120},{"fetRatio",4},{"fetOut",-4},
        {"laPeak",55},{"laGain",14},{"laMode",0},
        {"deess",55},{"deessRange",10},{"satDrive",60},{"satTone",15},{"satMix",100},{"limIn",2},{"ceiling",-0.5f}};
    static const V intimate[] = {
        {"input",0},{"hpf",60},{"low",2},{"mid",-2},{"high",3},{"drive",15},
        {"fetIn",-2},{"fetAtt",0.5f},{"fetRel",400},{"fetRatio",0},{"fetOut",0},
        {"laPeak",45},{"laGain",12},{"laMode",0},
        {"deess",35},{"deessRange",6},{"satDrive",22},{"satTone",-20},{"satMix",85},{"limIn",0},{"ceiling",-1.0f}};
    const V* values = index == 0 ? clean : index == 1 ? grunge : intimate;
    int count = index == 0 ? (int) std::size (clean)
              : index == 1 ? (int) std::size (grunge) : (int) std::size (intimate);
    for (int i = 0; i < count; ++i)
        if (auto* param = processor.apvts.getParameter (values[i].id))
            param->setValueNotifyingHost (
                param->convertTo0to1 (values[i].value));
}

// Round black VU meter in the layout of Simone's photo: cream face,
// scale 20..0 with red +2/+3 zone, percent dots, brass screws.
static void drawRoundVu (juce::Graphics& g, juce::Point<float> centre, float r,
                         float frac, const char* label)
{
    frac = juce::jlimit (0.0f, 1.0f, frac);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (centre.x - r, centre.y - r + 6.0f, r * 2, r * 2);
    juce::ColourGradient body (juce::Colour (0xff2c2c30), centre.x, centre.y - r,
                               juce::Colour (0xff0c0c0e), centre.x, centre.y + r, false);
    g.setGradientFill (body);
    g.fillEllipse (centre.x - r, centre.y - r, r * 2, r * 2);
    g.setColour (juce::Colour (0xff46464b));
    g.drawEllipse (centre.x - r, centre.y - r, r * 2, r * 2, 2.0f);
    // cream face
    juce::ColourGradient face (juce::Colour (0xffffedb8), centre.x, centre.y - r,
                               juce::Colour (0xfff2cf8a), centre.x, centre.y + r * 0.4f, false);
    g.setGradientFill (face);
    g.fillEllipse (centre.x - r * 0.88f, centre.y - r * 0.92f, r * 1.76f, r * 1.34f);
    // lower black mask with wavy top edge
    juce::Path mask;
    for (int i = 0; i <= 40; ++i)
    {
        float x = centre.x - r * 0.88f + 1.76f * r * (float) i / 40.0f;
        float y = centre.y + r * 0.30f
                - std::sin ((float) i / 40.0f * juce::MathConstants<float>::pi) * r * 0.22f;
        if (i == 0) mask.startNewSubPath (x, y); else mask.lineTo (x, y);
    }
    mask.lineTo (centre.x + r * 0.88f, centre.y + r * 0.95f);
    mask.lineTo (centre.x - r * 0.88f, centre.y + r * 0.95f);
    mask.closeSubPath();
    g.setGradientFill (body);
    g.fillPath (mask);
    g.setColour (juce::Colours::black);
    g.strokePath (mask, juce::PathStrokeType (juce::jmax (2.0f, r * 0.05f)));

    auto pivot = juce::Point<float> (centre.x, centre.y + r * 0.28f);
    auto pt = [&] (float f, float rr)
    {
        float ang = juce::MathConstants<float>::pi * (0.82f - f * 0.64f);
        return pivot + juce::Point<float> (std::cos (ang) * rr, -std::sin (ang) * rr);
    };
    // scale arc + red zone
    juce::Path arc, redArc;
    for (int i = 0; i <= 40; ++i)
    {
        auto q = pt ((float) i / 40.0f, r * 0.74f);
        if (i == 0) arc.startNewSubPath (q); else arc.lineTo (q);
        auto q2 = pt (0.78f + 0.22f * (float) i / 40.0f, r * 0.74f);
        if (i == 0) redArc.startNewSubPath (q2); else redArc.lineTo (q2);
    }
    g.setColour (juce::Colour (0xff1e1e1e));
    g.strokePath (arc, juce::PathStrokeType (juce::jmax (1.0f, r * 0.02f)));
    g.setColour (juce::Colour (0xffe61e14));
    g.strokePath (redArc, juce::PathStrokeType (juce::jmax (3.0f, r * 0.09f)));
    struct Mark { const char* text; float f; };
    static const Mark marks[] = { { "20", 0.02f }, { "10", 0.14f }, { "7", 0.24f },
                                  { "5", 0.34f }, { "3", 0.46f }, { "2", 0.56f },
                                  { "1", 0.66f }, { "0", 0.76f }, { "2", 0.90f },
                                  { "3", 1.00f } };
    g.setFont (juce::Font (juce::jmax (10.0f, r * 0.20f), juce::Font::bold));
    for (auto& m : marks)
    {
        bool red = m.f >= 0.85f;
        g.setColour (red ? juce::Colour (0xffe61e14) : juce::Colour (0xff191919));
        g.drawLine (juce::Line<float> (pt (m.f, r * 0.74f), pt (m.f, r * 0.82f)),
                    juce::jmax (1.0f, r * 0.025f));
        auto tp = pt (m.f, r * 0.94f);
        g.drawText (m.text, (int) tp.x - 16, (int) tp.y - 10, 32, 20,
                    juce::Justification::centred);
    }
    static const Mark pct[] = { { "20", 0.10f }, { "40", 0.30f }, { "60", 0.50f },
                                { "80", 0.66f }, { "100", 0.78f } };
    g.setFont (juce::Font (juce::jmax (7.0f, r * 0.11f), juce::Font::bold));
    g.setColour (juce::Colour (0xff191919));
    for (auto& m : pct)
    {
        auto q = pt (m.f, r * 0.60f);
        g.fillEllipse (q.x - 2.0f, q.y - 2.0f, 4.0f, 4.0f);
        g.drawText (m.text, (int) q.x - 16, (int) (q.y + r * 0.05f), 32, 14,
                    juce::Justification::centred);
    }
    g.setFont (juce::Font (juce::jmax (10.0f, r * 0.24f), juce::Font::bold));
    g.drawText (label, (int) (centre.x + r * 0.52f) - 24, (int) (centre.y + r * 0.16f) - 12,
                48, 24, juce::Justification::centred);
    if (juce::String (label) == "VU")
    {
        g.setColour (juce::Colour (0xffe61e14));
        g.drawText ("+", (int) (centre.x + r * 0.74f) - 12, (int) centre.y - 14,
                    24, 24, juce::Justification::centred);
    }
    for (float sx : { centre.x - r * 0.72f, centre.x + r * 0.72f })
    {
        juce::ColourGradient brass (juce::Colour (0xffd8b878), sx, centre.y + r * 0.14f,
                                    juce::Colour (0xff8a6530), sx, centre.y + r * 0.28f, false);
        g.setGradientFill (brass);
        g.fillEllipse (sx - r * 0.07f, centre.y + r * 0.14f, r * 0.14f, r * 0.14f);
    }
    // needle
    g.setColour (juce::Colour (0xff141414));
    g.drawLine (juce::Line<float> (pivot, pt (frac, r * 0.80f)),
                juce::jmax (2.0f, r * 0.045f));
    g.fillEllipse (pivot.x - r * 0.07f, pivot.y - r * 0.07f, r * 0.14f, r * 0.14f);
    // zero-adjust knob at the bottom
    g.setColour (juce::Colour (0xff1c1c1e));
    g.fillEllipse (centre.x - r * 0.11f, centre.y + r * 0.58f, r * 0.22f, r * 0.22f);
    g.setColour (juce::Colour (0xff3c3c41));
    g.drawEllipse (centre.x - r * 0.11f, centre.y + r * 0.58f, r * 0.22f, r * 0.22f, 1.5f);
}

void InnocenziVoiceStripAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Warm analog panel
    g.fillAll (juce::Colour (0xff101112));
    // Album cover background (Pushed Into Nasty Anger), darkened for legibility
    {
        static juce::Image cover = []
        {
            juce::MemoryOutputStream mos;
            juce::Base64::convertFromBase64 (mos, albumCoverBase64);
            return juce::ImageCache::getFromMemory (mos.getData(), mos.getDataSize());
        }();
        if (cover.isValid())
        {
            auto bounds = getLocalBounds().toFloat();
            float scale = juce::jmax (bounds.getWidth() / cover.getWidth(),
                                      bounds.getHeight() / cover.getHeight());
            float dw = cover.getWidth() * scale, dh = cover.getHeight() * scale;
            g.setOpacity (0.85f);
            g.drawImage (cover, juce::Rectangle<float> ((bounds.getWidth() - dw) * 0.5f,
                                                        (bounds.getHeight() - dh) * 0.42f,
                                                        dw, dh),
                         juce::RectanglePlacement::fillDestination);
            g.setOpacity (1.0f);
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRect (bounds);
        }
    }
    // chassis depth: drop shadow, body, top bevel light, bottom shade
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillRoundedRectangle (getLocalBounds().reduced (4).translated (0, 6).toFloat(), 16.0f);
    juce::ColourGradient chassis (juce::Colour (0x99222428), 0, 0,
                                  juce::Colour (0xcc17181a), 0, (float) getHeight(), false);
    g.setGradientFill (chassis);
    g.fillRoundedRectangle (getLocalBounds().reduced (6).toFloat(), 14.0f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawRoundedRectangle (getLocalBounds().reduced (7).toFloat(), 13.0f, 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (getLocalBounds().reduced (10).toFloat(), 11.0f, 3.0f);
    g.setColour (juce::Colour (0xff3d4046));
    g.drawRoundedRectangle (getLocalBounds().reduced (6).toFloat(), 14.0f, 1.5f);

    // Corner screws
    for (auto p : { juce::Point<int> (26, 26), { getWidth() - 26, 26 },
                    { 26, getHeight() - 26 }, { getWidth() - 26, getHeight() - 26 } })
    {
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse ((float) p.x - 8, (float) p.y - 5, 16, 16);
        juce::ColourGradient screw (juce::Colour (0xffd8c8a0), (float) p.x - 8, (float) p.y - 8,
                                    juce::Colour (0xff6a5a3c), (float) p.x + 8, (float) p.y + 8, false);
        g.setGradientFill (screw);
        g.fillEllipse ((float) p.x - 8, (float) p.y - 8, 16, 16);
        g.setColour (juce::Colour (0xff3a2f22));
        g.drawLine ((float) p.x - 6, (float) p.y + 3, (float) p.x + 6, (float) p.y - 3, 2.5f);
    }

    // Signature logo: white script, black outline, long I bars enclosing the name
    {
        auto sigFont = juce::Font (juce::Font::getDefaultSerifFontName(), 54.0f,
                                   juce::Font::bold | juce::Font::italic);
        g.setFont (sigFont);
        for (int dx = -2; dx <= 2; ++dx)
            for (int dy = -2; dy <= 2; ++dy)
            {
                g.setColour (juce::Colours::black);
                g.drawText ("Innocenzi", 40 + dx, 14 + dy, 440, 62,
                            juce::Justification::centredLeft);
            }
        g.setColour (juce::Colours::white);
        g.drawText ("Innocenzi", 40, 14, 440, 62, juce::Justification::centredLeft);
        // the I: two long bars above and below enclosing the other letters
        g.setColour (juce::Colours::black);
        g.fillRect (34, 12, 330, 7);
        g.fillRect (34, 70, 330, 7);
        g.setColour (juce::Colours::white);
        g.fillRect (36, 14, 326, 3);
        g.fillRect (36, 72, 326, 3);
        // Voice Strip in gold-outlined italic
        auto vsFont = juce::Font (juce::Font::getDefaultSerifFontName(), 30.0f,
                                  juce::Font::bold | juce::Font::italic);
        g.setFont (vsFont);
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy)
            {
                g.setColour (juce::Colour (0xffc08a4e));
                g.drawText ("Voice Strip", 44 + dx, 80 + dy, 340, 36,
                            juce::Justification::centredLeft);
            }
        g.setColour (juce::Colour (0xff17181a));
        g.drawText ("Voice Strip", 44, 80, 340, 36, juce::Justification::centredLeft);
    }

    // ---- Round analog VU meter (layout from Simone's photo) ----
    {
        float targetDb = processor.outputDb.load();
        vuDisplayDb += (targetDb - vuDisplayDb) * (targetDb > vuDisplayDb ? 0.45f : 0.12f);
        float frac = juce::jlimit (0.0f, 1.0f, (vuDisplayDb + 20.0f) / 23.0f);
        drawRoundVu (g, juce::Point<float> ((float) getWidth() * 0.5f, 74.0f),
                     68.0f, frac, "VU");
    }

    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (124);
    area.removeFromBottom (52);
    int sectionWidth = area.getWidth() / 6;
    static const juce::uint32 accents[] = { 0xff3b2113, 0xff3d4046, 0xffcfc5b0,
                                            0xff9b6fb3, 0xff1a1a1a, 0xff8c6d1f };
    g.setFont (juce::Font (16.0f, juce::Font::bold));
    for (int sIdx = 0; sIdx < 6; ++sIdx)
    {
        auto sec = area.withX (area.getX() + sIdx * sectionWidth)
                       .withWidth (sectionWidth - 8);
        auto secF = sec.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.60f));
        g.fillRoundedRectangle (secF.translated (0, 7.0f), 10.0f);
        // Harrison-style grey console panels
        {
            struct PanelPalette { juce::uint32 top, mid, bottom, header; };
            static const PanelPalette palettes[] = {
                { 0xff8a7f72, 0xff6f655a, 0xff554c43, 0xff2e2a26 }, // EQ warm grey
                { 0xff6e7278, 0xff54585e, 0xff3e4247, 0xff232629 }, // 1176 cool graphite
                { 0xff9a958a, 0xff7e7a70, 0xff625f56, 0xff33312c }, // LA-2A light warm
                { 0xff6d7683, 0xff555e6b, 0xff404854, 0xff262c35 }, // de-esser blue-grey
                { 0xff7d6f6a, 0xff625552, 0xff4a3f3c, 0xff2c2422 }, // saturator warm dark
                { 0xff7a7a76, 0xff60605c, 0xff484844, 0xff2a2a28 }  // limiter neutral
            };
            const auto& pal = palettes[sIdx];
            juce::ColourGradient panel (juce::Colour (pal.top), secF.getX(), secF.getY(),
                                        juce::Colour (pal.bottom), secF.getX(), secF.getBottom(), false);
            panel.addColour (0.45, juce::Colour (pal.mid).withAlpha (0.94f));
            g.setGradientFill (panel);
            g.fillRoundedRectangle (secF, 10.0f);
            if (sIdx <= 5)
            {
                // Photo backgrounds chosen by Simone: wood for NEVE EQ,
                // purple grunge for the 1176
                static juce::Image wood = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, eqWoodBase64);
                    return juce::ImageCache::getFromMemory (mos.getData(), mos.getDataSize());
                }();
                static juce::Image purple = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, purple1176Base64);
                    return juce::ImageCache::getFromMemory (mos.getData(), mos.getDataSize());
                }();
                static juce::Image white = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, whiteLa2aBase64);
                    return juce::ImageCache::getFromMemory (mos.getData(), mos.getDataSize());
                }();
                static juce::Image blue = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, blueDeesserBase64);
                    return juce::ImageCache::getFromMemory (mos.getData(), mos.getDataSize());
                }();
                static juce::Image red = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, redSaturatorBase64);
                    return juce::ImageCache::getFromMemory (mos.getData(), mos.getDataSize());
                }();
                static juce::Image gold = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, goldLimiterBase64);
                    return juce::ImageCache::getFromMemory (mos.getData(), mos.getDataSize());
                }();
                const juce::Image& bgImage = sIdx == 0 ? wood : sIdx == 1 ? purple
                                           : sIdx == 2 ? white : sIdx == 3 ? blue
                                           : sIdx == 4 ? red : gold;
                if (bgImage.isValid())
                {
                    juce::Graphics::ScopedSaveState save (g);
                    juce::Path clip;
                    clip.addRoundedRectangle (secF, 10.0f);
                    g.reduceClipRegion (clip);
                    g.drawImage (bgImage, secF, juce::RectanglePlacement::fillDestination);
                    // gentle darkening towards the bottom for label legibility
                    juce::ColourGradient shade (juce::Colours::transparentBlack,
                                                secF.getX(), secF.getY(),
                                                juce::Colour (0x591e0f05),
                                                secF.getX(), secF.getBottom(), false);
                    g.setGradientFill (shade);
                    g.fillRect (secF);
                }
            }
            // fine grain
            juce::Random rng (sIdx * 31 + 7);
            for (int i = 0; i < 350; ++i)
            {
                float xx = secF.getX() + rng.nextFloat() * secF.getWidth();
                float yy = secF.getY() + rng.nextFloat() * secF.getHeight();
                g.setColour (juce::Colours::white.withAlpha (0.03f));
                g.fillRect (xx, yy, 1.3f, 1.3f);
            }
            // dark header bar with lit IN button (drawn with title below)
            g.setColour (juce::Colour (pal.header));
            g.fillRoundedRectangle (secF.withHeight (44.0f), 10.0f);
            g.setColour (juce::Colour (0xff3a3a3a));
            g.fillRect (secF.getX() + 4, secF.getY() + 34, secF.getWidth() - 8, 10.0f);
        }
        // raised plate bevel: light top/left, shade bottom/right
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.drawRoundedRectangle (secF.reduced (1.5f), 9.0f, 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawRoundedRectangle (secF.reduced (4.0f), 8.0f, 2.0f);
        g.setColour (juce::Colour (accents[sIdx]));
        g.drawRoundedRectangle (secF, 10.0f, 2.0f);
        g.fillRect (sec.getX() + 14, sec.getY() + 34, sec.getWidth() - 28, 3);
        g.setColour (juce::Colours::white);
        g.drawText (sectionNames[sIdx], sec.getX(), sec.getY() + 8,
                    sec.getWidth(), 24, juce::Justification::centred);
    }

    // Mini round GR meters inside 1176 and LA-2A, same VU layout
    for (int sIdx : { 1, 2 })
    {
        auto sec = area.withX (area.getX() + sIdx * sectionWidth)
                       .withWidth (sectionWidth - 8);
        float grDb = sIdx == 1 ? processor.gr1176Db.load() : processor.grLa2aDb.load();
        // needle rests at right (0 GR) and swings left with reduction
        float frac = 1.0f - juce::jlimit (0.0f, 1.0f, -grDb / 20.0f);
        drawRoundVu (g, juce::Point<float> ((float) sec.getCentreX(),
                                            (float) sec.getBottom() - 54.0f),
                     48.0f, frac, "GR");
    }

    // Gain reduction readout
    auto meter = meterBounds;
    g.setColour (juce::Colour (0xff241b14));
    g.fillRoundedRectangle (meter.toFloat(), 6.0f);
    float gr = juce::jlimit (0.0f, 20.0f, -(processor.gr1176Db.load() + processor.grLa2aDb.load() + processor.grLimiterDb.load()));
    auto filled = meter.withWidth ((int) (meter.getWidth() * gr / 20.0f));
    g.setColour (juce::Colour (0xffc08a4e));
    g.fillRoundedRectangle (filled.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xfff2e4c4));
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.drawText ("GR  1176 " + juce::String (processor.gr1176Db.load(), 1) + " dB    LA-2A " + juce::String (processor.grLa2aDb.load(), 1) + " dB    LIM " + juce::String (processor.grLimiterDb.load(), 1) + " dB",
                meter.getX() + 12, meter.getY(), 640, meter.getHeight(),
                juce::Justification::centredLeft);
}

void InnocenziVoiceStripAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    auto top = area.removeFromTop (124);
    vuBounds = juce::Rectangle<int> (top.getCentreX() - 170, top.getY() + 4, 340, 112);
    presetClean.setBounds (top.removeFromRight (110).reduced (4, 38));
    presetGrunge.setBounds (top.removeFromRight (150).reduced (4, 38));
    presetIntimate.setBounds (top.removeFromRight (120).reduced (4, 38));

    auto bottom = area.removeFromBottom (52);
    meterBounds = bottom.reduced (0, 12);

    int sectionWidth = area.getWidth() / 6;
    int counters[6] = { 0, 0, 0, 0, 0, 0 };
    int totals[6] = { 0, 0, 0, 0, 0, 0 };
    for (auto& k : knobs) totals[k->section]++;

    for (auto& k : knobs)
    {
        int sIdx = k->section;
        int idx = counters[sIdx]++;
        int cols = 2;
        int rows = (totals[sIdx] + cols - 1) / cols;
        auto sec = area.withX (area.getX() + sIdx * sectionWidth)
                       .withWidth (sectionWidth - 8);
        sec.removeFromTop (44);
        if (sIdx == 1 || sIdx == 2) sec.removeFromBottom (100);
        int cellW = sec.getWidth() / cols;
        int cellH = sec.getHeight() / rows;
        auto cell = juce::Rectangle<int> (sec.getX() + (idx % cols) * cellW,
                                          sec.getY() + (idx / cols) * cellH,
                                          cellW, cellH).reduced (6);
        k->label.setBounds (cell.removeFromTop (20));
        k->slider.setBounds (cell);
    }
}

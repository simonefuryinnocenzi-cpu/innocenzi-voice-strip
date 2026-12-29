#include "PluginEditor.h"
#include "AlbumCover.h"
#include "EqWood.h"
#include "Purple1176.h"
#include "WhiteLa2a.h"
#include "BlueDeesser.h"
#include "RedSaturator.h"
#include "GoldLimiter.h"
#include "ChassisBlack.h"
#include "GoldFrame.h"
#include "LogoInnocenzi.h"
#include "SilverSolo.h"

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
    juce::Colour cap = section == 4 ? juce::Colour (0xff3a6ea8)
                     : section == 0 || section >= 5 ? juce::Colour (0xffc0271d)
                     : (knobIdx % 4 == 3 ? juce::Colour (0xff2e2e30)
                                         : juce::Colour (0xffe8e2d4));

    if (section == 0)
    {
        // Solo/610 aluminium skirt knob (Simone's photo): numbered silver
        // skirt 0-9, black ribbed body, silver top cap, white pointer.
        float r = radius * 0.82f;
        g.setColour (juce::Colours::black.withAlpha (0.70f));
        g.fillEllipse (centre.x - r - 8.0f, centre.y - r + 4.0f, (r + 8.0f) * 2.0f, (r + 8.0f) * 2.0f);
        juce::ColourGradient skirt (juce::Colour (0xffe2e4e8), centre.x - r, centre.y - r,
                                    juce::Colour (0xff9a9ca2), centre.x + r, centre.y + r, false);
        g.setGradientFill (skirt);
        g.fillEllipse (centre.x - r - 9.0f, centre.y - r - 9.0f, (r + 9.0f) * 2.0f, (r + 9.0f) * 2.0f);
        g.setColour (juce::Colour (0xff46464c));
        g.drawEllipse (centre.x - r - 9.0f, centre.y - r - 9.0f, (r + 9.0f) * 2.0f, (r + 9.0f) * 2.0f, 2.0f);
        g.setFont (juce::Font (11.0f, juce::Font::bold));
        g.setColour (juce::Colour (0xff1e1e22));
        for (int n = 0; n < 10; ++n)
        {
            float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * (float) n / 9.0f;
            float nx = centre.x + std::sin (a) * (r + 1.0f);
            float ny = centre.y - std::cos (a) * (r + 1.0f);
            g.drawText (juce::String (n), (int) nx - 8, (int) ny - 7, 16, 14,
                        juce::Justification::centred);
        }
        float br = r * 0.72f;
        g.setColour (juce::Colour (0xff18181b));
        g.fillEllipse (centre.x - br, centre.y - br, br * 2.0f, br * 2.0f);
        for (int j = 0; j < 40; ++j)
        {
            float a = juce::MathConstants<float>::twoPi * (float) j / 40.0f;
            g.setColour (j % 2 == 0 ? juce::Colour (0xff5a5a62) : juce::Colour (0xff08080a));
            g.drawLine (centre.x + std::sin (a) * br, centre.y - std::cos (a) * br,
                        centre.x + std::sin (a) * br * 0.86f, centre.y - std::cos (a) * br * 0.86f, 2.0f);
        }
        float tr = br * 0.62f;
        juce::ColourGradient topCap (juce::Colour (0xfff0f2f5), centre.x - tr, centre.y - tr,
                                     juce::Colour (0xffa8abb2), centre.x + tr, centre.y + tr, false);
        g.setGradientFill (topCap);
        g.fillEllipse (centre.x - tr, centre.y - tr, tr * 2.0f, tr * 2.0f);
        g.setColour (juce::Colour (0xff5a5a62));
        g.drawEllipse (centre.x - tr, centre.y - tr, tr * 2.0f, tr * 2.0f, 2.0f);
        g.setColour (juce::Colours::white);
        g.drawLine (centre.x, centre.y,
                    centre.x + std::sin (angle) * br * 0.95f,
                    centre.y - std::cos (angle) * br * 0.95f, 3.0f);
        return;
    }
    if (section == 1)
    {
        // Neve-style coloured knobs from Simone's photo (EQ section):
        // silver skirt disc, coloured body, pointer fin with white line.
        static const juce::uint32 neveColours[] = { 0xff1f7fc4, 0xff9a9a9a,
                                                    0xff1f7fc4, 0xff232323 };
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
        g.setColour ((section == 0 || section == 3 || section == 6) ? juce::Colour (0xff2a2a28).withAlpha (major ? 0.85f : 0.50f)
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
    g.setColour (section == 4 ? juce::Colour (0xff2a4a2a) : juce::Colour (0xfff2e4c4));
    g.fillPath (pointer);
}


// Section geometry: the Solo/610 preamp is a slimmer strip than the rest.
static juce::Rectangle<int> sectionBounds (juce::Rectangle<int> area, int sIdx)
{
    const int soloWidth = 150;
    int otherWidth = (area.getWidth() - soloWidth) / 6;
    int x = area.getX() + (sIdx == 0 ? 0 : soloWidth + (sIdx - 1) * otherWidth);
    int w = (sIdx == 0 ? soloWidth : otherWidth) - 8;
    return area.withX (x).withWidth (w);
}

//==============================================================================
struct KnobDef { const char* id; const char* label; int section; };
static const KnobDef knobDefs[] = {
    { "soloGain", "Gain", 0 }, { "soloLevel", "Level", 0 },
    { "soloZ", "Impedance", 0 },
    { "input", "Input", 1 }, { "hpf", "High Pass", 1 },
    { "lowFreq", "Low Freq", 1 }, { "low", "Low", 1 },
    { "midFreq", "Mid Freq", 1 }, { "mid", "Mid", 1 },
    { "high", "High 12k", 1 }, { "drive", "Drive", 1 },
    { "fetIn", "Input", 2 }, { "fetAtt", "Attack", 2 },
    { "fetRel", "Release", 2 }, { "fetRatio", "Ratio", 2 },
    { "fetOut", "Output", 2 },
    { "laPeak", "Peak Red.", 3 }, { "laGain", "Gain", 3 },
    { "laMode", "Mode", 3 },
    { "deess", "Amount", 4 }, { "deessFreq", "Freq", 4 },
    { "deessRange", "Range", 4 },
    { "satDrive", "Drive", 5 }, { "satTone", "Tone", 5 },
    { "satMix", "Mix", 5 },
    { "limIn", "Input", 6 }, { "ceiling", "Ceiling", 6 },
    { "limRel", "Release", 6 },
};
static const char* sectionNames[] = { "SOLO/610", "NEVE EQ", "1176", "LA-2A", "DE-ESSER", "SATURATOR", "LIMITER" };

InnocenziVoiceStripAudioProcessorEditor::InnocenziVoiceStripAudioProcessorEditor
    (InnocenziVoiceStripAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    int sectionCounters[7] = { 0, 0, 0, 0, 0, 0, 0 };
    for (auto& def : knobDefs)
    {
        auto knob = std::make_unique<Knob>();
        knob->section = def.section;
        knob->slider.getProperties().set ("section", def.section);
        knob->slider.getProperties().set ("knobIndex", sectionCounters[def.section]++);
        knob->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
        knob->slider.setColour (juce::Slider::textBoxTextColourId,
                                (def.section == 0 || def.section == 3 || def.section == 6) ? juce::Colour (0xff2a2a28) : juce::Colours::white);
        knob->label.setText (def.label, juce::dontSendNotification);
        knob->label.setJustificationType (juce::Justification::centred);
        knob->label.setFont (juce::Font (10.5f, juce::Font::bold));
        knob->label.setMinimumHorizontalScale (0.65f);
        knob->label.setColour (juce::Label::textColourId,
                               (def.section == 0 || def.section == 3 || def.section == 6) ? juce::Colour (0xff2a2a28) : juce::Colours::white);
        knob->slider.setAlpha (0.0f);
        addAndMakeVisible (knob->slider);
        knob->label.setVisible (false);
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
    for (int i = 0; i < 7; ++i)
    {
        inButtons[i].setButtonText ("");
        inButtons[i].setAlpha (0.0f); // invisible click target over the drawn IN cap
        addAndMakeVisible (inButtons[i]);
        inAttachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, "in" + juce::String (i), inButtons[i]);
    }
    presetClean.onClick    = [this] { applyPreset (0); };
    presetGrunge.onClick   = [this] { applyPreset (1); };
    presetIntimate.onClick = [this] { applyPreset (2); };

    setResizable (true, true);
    setResizeLimits (660, 264, 3300, 1320); // zoom 40% - 200%
    getConstrainer()->setFixedAspectRatio (1650.0 / 660.0);
    setSize (1238, 495); // opens at 75% so it fits the screen; drag corner to zoom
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

// SSL-style LED bargraph meter: black inset, green/yellow/red segments.
static void drawLedMeter (juce::Graphics& g, juce::Rectangle<float> bounds,
                          float frac, const char* label, int segments)
{
    frac = juce::jlimit (0.0f, 1.0f, frac);
    g.setColour (juce::Colour (0xff08080a));
    g.fillRoundedRectangle (bounds.expanded (4.0f), 8.0f);
    g.setColour (juce::Colour (0xff46464b));
    g.drawRoundedRectangle (bounds.expanded (4.0f), 8.0f, 2.0f);
    g.setColour (juce::Colour (0xff101012));
    g.fillRoundedRectangle (bounds, 6.0f);
    float segW = (bounds.getWidth() - 16.0f) / (float) segments;
    int lit = (int) std::round (frac * (float) segments);
    for (int i = 0; i < segments; ++i)
    {
        float f = segments > 1 ? (float) i / (float) (segments - 1) : 0.0f;
        juce::Colour col = f < 0.62f ? juce::Colour (0xff28dc5a)
                         : f < 0.85f ? juce::Colour (0xfffac828)
                                     : juce::Colour (0xfff03223);
        if (i >= lit)
            col = col.withMultipliedBrightness (0.18f);
        float x = bounds.getX() + 8.0f + (float) i * segW;
        auto seg = juce::Rectangle<float> (x + 1.0f, bounds.getY() + 8.0f,
                                           segW - 3.0f, bounds.getHeight() - 30.0f);
        g.setColour (col);
        g.fillRoundedRectangle (seg, 2.0f);
        if (i < lit)
        {
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.fillRoundedRectangle (seg.withHeight (5.0f).translated (1.0f, 1.0f), 2.0f);
        }
    }
    struct Mark { const char* text; float f; };
    static const Mark vuMarks[] = { { "-20", 0.0f }, { "-10", 0.43f }, { "-5", 0.65f },
                                    { "-3", 0.74f }, { "0", 0.87f }, { "+3", 1.0f } };
    static const Mark grMarks[] = { { "-20", 0.0f }, { "-10", 0.5f },
                                    { "-5", 0.75f }, { "0", 1.0f } };
    bool isVu = juce::String (label) == "VU";
    const Mark* marks = isVu ? vuMarks : grMarks;
    int count = isVu ? 6 : 4;
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.setColour (juce::Colour (0xffe6e6e6));
    for (int i = 0; i < count; ++i)
    {
        float x = bounds.getX() + 8.0f + marks[i].f * (bounds.getWidth() - 16.0f);
        g.drawText (marks[i].text, (int) x - 16, (int) bounds.getBottom() - 18, 32, 14,
                    juce::Justification::centred);
    }
    g.setColour (juce::Colour (0xffffd278));
    g.drawText (label, (int) bounds.getRight() - 40, (int) bounds.getBottom() - 18, 32, 14,
                juce::Justification::centredRight);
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

void InnocenziVoiceStripAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 1650.0f));
    g.addTransform (juce::AffineTransform::scale (1650.0f / 1650.0f));
    // Warm analog panel
    g.fillAll (juce::Colour (0xff101112));
    // Black brushed chassis texture chosen by Simone
    {
        static juce::Image chassisImg = []
        {
            juce::MemoryOutputStream mos;
            juce::Base64::convertFromBase64 (mos, chassisBlackBase64);
            return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
        }();
        if (chassisImg.isValid())
        {
            juce::Graphics::ScopedSaveState save (g);
            juce::Path clip;
            clip.addRoundedRectangle (juce::Rectangle<int> (0, 0, 1650, 660).reduced (6).toFloat(), 14.0f);
            g.reduceClipRegion (clip);
            g.drawImage (chassisImg, juce::Rectangle<int> (0, 0, 1650, 660).toFloat(),
                         juce::RectanglePlacement::fillDestination);
        }
    }
    

    // rotating caps aligned on photographed knobs
    for (auto& k : knobs)
    {
        auto b = k->slider.getBounds().toFloat();
        float cx = b.getCentreX(), cy = b.getCentreY() - 8.0f;
        float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.34f;
        double norm = k->slider.valueToProportionOfLength (k->slider.getValue());
        float ang = juce::MathConstants<float>::pi * 0.75f
                  + (float) norm * juce::MathConstants<float>::pi * 1.5f;
        drawRotatingCap (g, cx, cy, r, norm, juce::Colour (0xff2c2f36), juce::Colours::white);
    }
    return;
    // chassis depth: drop shadow, body, top bevel light, bottom shade
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillRoundedRectangle (juce::Rectangle<int> (0, 0, 1650, 660).reduced (4).translated (0, 6).toFloat(), 16.0f);
    juce::ColourGradient chassis (juce::Colour (0x33222428), 0, 0,
                                  juce::Colour (0x5517181a), 0, 660.0f, false);
    g.setGradientFill (chassis);
    g.fillRoundedRectangle (juce::Rectangle<int> (0, 0, 1650, 660).reduced (6).toFloat(), 14.0f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawRoundedRectangle (juce::Rectangle<int> (0, 0, 1650, 660).reduced (7).toFloat(), 13.0f, 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (juce::Rectangle<int> (0, 0, 1650, 660).reduced (10).toFloat(), 11.0f, 3.0f);
    g.setColour (juce::Colour (0xff3d4046));
    g.drawRoundedRectangle (juce::Rectangle<int> (0, 0, 1650, 660).reduced (6).toFloat(), 14.0f, 1.5f);

    // Corner screws
    for (auto p : { juce::Point<int> (26, 26), { 1650 - 26, 26 },
                    { 26, 660 - 26 }, { 1650 - 26, 660 - 26 } })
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

    // Innocenzi logo in Amalfi Coast script (Simone's chosen font), white on black chassis
    {
        static juce::Image logoImg = []
        {
            juce::MemoryOutputStream mos;
            juce::Base64::convertFromBase64 (mos, logoInnocenziBase64);
            return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
        }();
        if (logoImg.isValid())
            g.drawImage (logoImg, juce::Rectangle<float> (34.0f, 0.0f, 330.0f,
                                                         330.0f * (float) logoImg.getHeight()
                                                             / (float) logoImg.getWidth()),
                         juce::RectanglePlacement::fillDestination);
        // Voice Strip: smaller, 3D gold lettering
        auto vsFont = juce::Font (juce::Font::getDefaultSerifFontName(), 17.0f,
                                  juce::Font::bold | juce::Font::italic);
        g.setFont (vsFont);
        struct Layer { int dx, dy; juce::uint32 colour; };
        static const Layer layers[] = { { 3, 4, 0xff000000 }, { 2, 3, 0xff462d0f },
                                        { 1, 2, 0xff8c5f28 }, { 0, 1, 0xffd2a05a } };
        for (auto& layer : layers)
        {
            g.setColour (juce::Colour (layer.colour));
            g.drawText ("Voice Strip", 54 + layer.dx, 94 + layer.dy, 300, 24,
                        juce::Justification::centredLeft);
        }
        g.setColour (juce::Colour (0xfffff0c8).withAlpha (0.8f));
        g.drawText ("Voice Strip", 53, 93, 300, 24, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xffc08a4e));
        g.drawText ("Voice Strip", 54, 94, 300, 24, juce::Justification::centredLeft);
    }

    // ---- SSL-style LED VU meter ----
    {
        float targetDb = processor.outputDb.load();
        vuDisplayDb += (targetDb - vuDisplayDb) * (targetDb > vuDisplayDb ? 0.45f : 0.12f);
        float frac = juce::jlimit (0.0f, 1.0f, (vuDisplayDb + 20.0f) / 23.0f);
        drawLedMeter (g, juce::Rectangle<float> (1650.0f * 0.5f - 170.0f,
                                                 28.0f, 340.0f, 92.0f),
                      frac, "VU", 28);
    }

    auto area = juce::Rectangle<int> (0, 0, 1650, 660).reduced (16);
    area.removeFromTop (124);
    area.removeFromBottom (52);
    static const juce::uint32 accents[] = { 0xff8c6d1f, 0xff3b2113, 0xff3d4046, 0xffcfc5b0,
                                            0xff9b6fb3, 0xff1a1a1a, 0xff8c6d1f };
    g.setFont (juce::Font (17.0f, juce::Font::bold));
    for (int sIdx = 0; sIdx < 7; ++sIdx)
    {
        auto sec = sectionBounds (area, sIdx);
        auto secF = sec.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.60f));
        g.fillRoundedRectangle (secF.translated (0, 7.0f), 10.0f);
        // Harrison-style grey console panels
        {
            struct PanelPalette { juce::uint32 top, mid, bottom, header; };
            static const PanelPalette palettes[] = {
                { 0xffd8cdb6, 0xffc9b995, 0xffa8946f, 0xff2e2a26 }, // Solo/610 cream
                { 0xff1d3a5f, 0xff16294a, 0xff0e1c33, 0xff0a1526 }, // EQ Neve 88R deep blue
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
            if (sIdx >= 0)
            {
                // Photo backgrounds chosen by Simone: wood for NEVE EQ,
                // purple grunge for the 1176
                static juce::Image silver = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, silverSoloBase64);
                    return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
                }();
                static juce::Image wood = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, eqWoodBase64);
                    return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
                }();
                static juce::Image purple = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, purple1176Base64);
                    return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
                }();
                static juce::Image white = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, whiteLa2aBase64);
                    return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
                }();
                static juce::Image blue = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, blueDeesserBase64);
                    return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
                }();
                static juce::Image red = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, redSaturatorBase64);
                    return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
                }();
                static juce::Image gold = []
                {
                    juce::MemoryOutputStream mos;
                    juce::Base64::convertFromBase64 (mos, goldLimiterBase64);
                    return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
                }();
                const juce::Image& bgImage = sIdx == 0 ? silver : sIdx == 1 ? wood : sIdx == 2 ? purple
                                           : sIdx == 3 ? white : sIdx == 4 ? blue
                                           : sIdx == 5 ? red : gold;
                if (sIdx != 1 && bgImage.isValid()) // EQ: painted 88R blue panel, no photo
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
        // gold picture frame around every section (Simone's photo)
        {
            static juce::Image frameImg = []
            {
                juce::MemoryOutputStream mos;
                juce::Base64::convertFromBase64 (mos, goldFrameBase64);
                return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
            }();
            if (frameImg.isValid())
                g.drawImage (frameImg, secF, juce::RectanglePlacement::fillDestination);
        }
        // raised plate bevel: light top/left, shade bottom/right
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.drawRoundedRectangle (secF.reduced (1.5f), 9.0f, 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawRoundedRectangle (secF.reduced (4.0f), 8.0f, 2.0f);
        g.setColour (juce::Colour (accents[sIdx]));
        g.drawRoundedRectangle (secF, 10.0f, 2.0f);
        g.fillRect (sec.getX() + 14, sec.getY() + 34, sec.getWidth() - 28, 3);
        // 3D embossed section title: dark extrusion, bevel light, face
        g.setFont (juce::Font (sIdx == 0 ? 13.0f : 17.0f, juce::Font::bold));
        {
            struct Layer { int dx, dy; juce::uint32 colour; };
            static const Layer layers[] = { { 3, 4, 0xff000000 }, { 2, 3, 0xff19191c },
                                            { 1, 2, 0xff46464b }, { 0, 1, 0xff828287 } };
            for (auto& layer : layers)
            {
                g.setColour (juce::Colour (layer.colour));
                g.drawText (sectionNames[sIdx], sec.getX() + layer.dx,
                            sec.getY() + 8 + layer.dy, sec.getWidth(), 24,
                            juce::Justification::centred);
            }
            g.setColour (juce::Colours::white.withAlpha (0.75f));
            g.drawText (sectionNames[sIdx], sec.getX() - 1, sec.getY() + 7,
                        sec.getWidth(), 24, juce::Justification::centred);
            g.setColour (juce::Colour (0xfff5f2eb));
            g.drawText (sectionNames[sIdx], sec.getX(), sec.getY() + 8,
                        sec.getWidth(), 24, juce::Justification::centred);
        }
        // Analog IN push-button: metal bezel, bakelite cap, jewel lamp
        {
            float bx = (float) sec.getRight() - 28.0f;
            float by = (float) sec.getY() + 22.0f;
            g.setColour (juce::Colours::black.withAlpha (0.75f));
            g.fillEllipse (bx - 17.0f, by - 15.0f, 34.0f, 32.0f);
            g.setColour (juce::Colour (0xff96989e));
            g.fillEllipse (bx - 16.0f, by - 16.0f, 32.0f, 32.0f);
            g.setColour (juce::Colour (0xff2d2d32));
            g.drawEllipse (bx - 16.0f, by - 16.0f, 32.0f, 32.0f, 2.0f);
            g.setColour (juce::Colour (0xff46464c));
            g.fillEllipse (bx - 13.0f, by - 13.0f, 26.0f, 26.0f);
            bool inOn = processor.apvts.getRawParameterValue ("in" + juce::String (sIdx))->load() > 0.5f;
            juce::ColourGradient cap (inOn ? juce::Colour (0xffd84a34) : juce::Colour (0xff5a3a34), bx - 8.0f, by - 10.0f,
                                      inOn ? juce::Colour (0xff7a1408) : juce::Colour (0xff2e1c18), bx + 10.0f, by + 12.0f, false);
            g.setGradientFill (cap);
            g.fillEllipse (bx - 11.0f, by - 11.0f, 22.0f, 22.0f);
            g.setColour (juce::Colour (0xff3c0a06));
            g.drawEllipse (bx - 11.0f, by - 11.0f, 22.0f, 22.0f, 2.0f);
            g.setColour (juce::Colours::white.withAlpha (0.45f));
            g.fillEllipse (bx - 8.0f, by - 10.0f, 13.0f, 8.0f);
            g.setColour (juce::Colour (0xffffebdc));
            g.setFont (juce::Font (10.0f, juce::Font::bold));
            g.drawText ("IN", (int) bx - 14, (int) by - 7, 28, 14,
                        juce::Justification::centred);
            // jewel pilot lamp
            g.setColour (inOn ? juce::Colour (0xffff3c28) : juce::Colour (0xff4a2018));
            g.fillEllipse (bx - 20.0f, by - 4.0f, 6.0f, 6.0f);
            g.setColour (juce::Colour (0xff50140a));
            g.drawEllipse (bx - 20.0f, by - 4.0f, 6.0f, 6.0f, 1.0f);
        }
    }

    // Mini LED GR meters inside 1176 and LA-2A, SSL style
    for (int sIdx : { 2, 3 })
    {
        auto sec = sectionBounds (area, sIdx);
        float grDb = sIdx == 2 ? processor.gr1176Db.load() : processor.grLa2aDb.load();
        // needle rests at right (0 GR) and swings left with reduction
        float frac = 1.0f - juce::jlimit (0.0f, 1.0f, -grDb / 20.0f);
        float grW = (float) sec.getWidth() - 36.0f;
        drawLedMeter (g, juce::Rectangle<float> ((float) sec.getCentreX() - grW * 0.5f,
                                                 (float) sec.getBottom() - 84.0f,
                                                 grW, 64.0f),
                      frac, "GR", 16);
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
    // ---- Ageing: patina, scratches, dust, vignette over the whole face ----
    {
        juce::Random rng (7);
        for (int i = 0; i < 90; ++i)
        {
            float x = rng.nextFloat() * 1650.0f;
            float y = rng.nextFloat() * 660.0f;
            float r = 30.0f + rng.nextFloat() * 140.0f;
            auto col = rng.nextBool() ? juce::Colour (0xff785528)
                                      : juce::Colour (0xff3c2d1e);
            g.setColour (col.withAlpha (0.05f + rng.nextFloat() * 0.10f));
            g.fillEllipse (x - r, y - r * 0.6f, r * 2.0f, r * 1.2f);
        }
        for (int i = 0; i < 260; ++i)
        {
            float x = rng.nextFloat() * 1650.0f;
            float y = rng.nextFloat() * 660.0f;
            float len = 8.0f + rng.nextFloat() * 82.0f;
            float ang = rng.nextFloat() * juce::MathConstants<float>::twoPi;
            bool light = rng.nextFloat() < 0.6f;
            g.setColour ((light ? juce::Colour (0xffe6dcc8)
                                : juce::Colour (0xff140f0a))
                             .withAlpha (0.14f + rng.nextFloat() * 0.30f));
            g.drawLine (x, y, x + len * std::cos (ang), y + len * std::sin (ang), 1.0f);
        }
        for (int i = 0; i < 2600; ++i)
        {
            float x = rng.nextFloat() * 1650.0f;
            float y = rng.nextFloat() * 660.0f;
            float r = 0.5f + rng.nextFloat() * 1.7f;
            bool light = rng.nextFloat() < 0.55f;
            g.setColour ((light ? juce::Colour (0xffebe1cd)
                                : juce::Colour (0xff0f0c08))
                             .withAlpha (0.12f + rng.nextFloat() * 0.35f));
            g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);
        }
        // clear lacquer: diagonal gloss sheen over the whole face
        for (int band = 0; band < 2; ++band)
        {
            float baseX = band == 0 ? -80.0f : 1650.0f * 0.55f;
            float peak = band == 0 ? 0.20f : 0.11f;
            for (int i = 0; i < 90; ++i)
            {
                float t = (float) i / 89.0f;
                float alpha = peak * (1.0f - std::abs (t - 0.5f) * 2.0f);
                float x = baseX + t * 620.0f;
                g.setColour (juce::Colours::white.withAlpha (alpha));
                g.drawLine (x, 660.0f, x + 420.0f, 0.0f, 9.0f);
            }
        }
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawRoundedRectangle (juce::Rectangle<int> (0, 0, 1650, 660).reduced (8).toFloat(), 13.0f, 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.drawLine (30.0f, 14.0f, 1650.0f - 30.0f, 14.0f, 3.0f);
        // vignette: darken the edges
        juce::ColourGradient vig (juce::Colours::transparentBlack,
                                  1650.0f * 0.5f, 660.0f * 0.5f,
                                  juce::Colour (0xaa120c07),
                                  1650.0f, 660.0f, true);
        g.setGradientFill (vig);
        g.fillRect (juce::Rectangle<int> (0, 0, 1650, 660));
    }
}

void InnocenziVoiceStripAudioProcessorEditor::resized()
{
    float scaleF = (float) getWidth() / 1650.0f;
    auto SB = [scaleF] (juce::Rectangle<int> r) { return juce::Rectangle<float> (r.getX()*scaleF, r.getY()*scaleF, r.getWidth()*scaleF, r.getHeight()*scaleF).toNearestInt(); };
    auto area = juce::Rectangle<int> (0, 0, 1650, 660).reduced (16);
    auto top = area.removeFromTop (124);
    vuBounds = juce::Rectangle<int> (top.getCentreX() - 170, top.getY() + 4, 340, 112);
    presetClean.setBounds (SB (juce::Rectangle<int> (top.removeFromRight (110).reduced (4, 38))));
    presetGrunge.setBounds (SB (juce::Rectangle<int> (top.removeFromRight (150).reduced (4, 38))));
    presetIntimate.setBounds (SB (juce::Rectangle<int> (top.removeFromRight (120).reduced (4, 38))));

    auto bottom = area.removeFromBottom (52);
    meterBounds = bottom.reduced (0, 12);

    for (int i = 0; i < 7; ++i)
    {
        auto sec = sectionBounds (area, i);
        inButtons[i].setBounds (SB (juce::Rectangle<int> (sec.getRight() - 46, sec.getY() + 4, 36, 36)));
    }
    int counters[7] = { 0, 0, 0, 0, 0, 0, 0 };
    int totals[7] = { 0, 0, 0, 0, 0, 0, 0 };
    for (auto& k : knobs) totals[k->section]++;

    for (auto& k : knobs)
    {
        int sIdx = k->section;
        int idx = counters[sIdx]++;
        int cols = (sIdx == 0 ? 1 : 2); // Solo/610 knobs in a single column
        int rows = (totals[sIdx] + cols - 1) / cols;
        auto sec = sectionBounds (area, sIdx);
        sec.removeFromTop (44);
        if (sIdx == 2 || sIdx == 3) sec.removeFromBottom (100);
        int cellW = sec.getWidth() / cols;
        int cellH = sec.getHeight() / rows;
        auto cell = juce::Rectangle<int> (sec.getX() + (idx % cols) * cellW,
                                          sec.getY() + (idx / cols) * cellH,
                                          cellW, cellH).reduced (10, 6);
        k->label.setBounds (SB (juce::Rectangle<int> (cell.removeFromTop (16))));
        k->slider.setBounds (SB (juce::Rectangle<int> (cell)));
    }
}

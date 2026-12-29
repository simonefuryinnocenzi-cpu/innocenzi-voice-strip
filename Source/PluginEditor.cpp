#include "PluginEditor.h"
#include "AlbumCover.h"
#include "EqWood.h"
#include "Purple1176.h"
#include "WhiteLa2a.h"
#include "BlueDeesser.h"
#include "RedSaturator.h"
#include "GoldLimiter.h"
#include "ChassisBlack.h"
#include "KnobPhoto.h"
#include "KnobRed.h"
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
        g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 11.0f, juce::Font::bold));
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
        knob->label.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 10.5f, juce::Font::bold));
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
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 10.0f, juce::Font::bold));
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

static const int sectionKnobCounts[7] = { 3, 8, 5, 3, 3, 3, 3 };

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

void InnocenziVoiceStripAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 1650.0f));
    auto loadImg = [] (const char* b64)
    {
        juce::MemoryOutputStream mos;
        juce::Base64::convertFromBase64 (mos, b64);
        return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
    };
    static juce::Image shell = loadImg (chassisBlackBase64);
    static juce::Image knobImg = loadImg (knobPhotoBase64);
    static juce::Image knobRed = loadImg (knobRedBase64);
    if (shell.isValid())
        g.drawImage (shell, juce::Rectangle<float> (0, 0, 1650, 660),
                     juce::RectanglePlacement::fillDestination);
    else
        g.fillAll (juce::Colour (0xff101112));
    static const float secX[7][2] = { {35,261},{261,487},{487,711},{711,936},
                                      {936,1162},{1162,1386},{1386,1615} };
    static const char* shortLabels[28] = {
        "Gain","Level","Imped.","Input","Hi Pass","Low Fr.","Low","Mid Fr.","Mid","High","Drive",
        "Input","Attack","Release","Ratio","Output","Peak","Gain","Mode",
        "Amount","Freq","Range","Drive","Tone","Mix","Input","Ceiling","Release" };
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 13.0f, juce::Font::bold));
    size_t idx = 0;
    for (int sec = 0; sec < 7; ++sec)
    {
        int count = sectionKnobCounts[sec];
        float cxSec = (secX[sec][0] + secX[sec][1]) * 0.5f;
        int rows = sec == 0 ? count : (count + 1) / 2;
        float top = sec == 0 ? 245.0f : 375.0f - (rows - 1) * 58.0f;
        for (int i = 0; i < count && idx < knobs.size(); ++i, ++idx)
        {
            float cx, cy;
            if (sec == 0) { cx = cxSec; cy = top + i * 150.0f; }
            else
            {
                int row = i / 2;
                bool pair = (i + 1 < count) || (i % 2 == 1);
                cx = pair ? cxSec + (i % 2 == 0 ? -54.0f : 54.0f) : cxSec;
                cy = top + row * 116.0f;
            }
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillEllipse (cx - 40, cy - 34, 80, 80);
            g.setColour (juce::Colour (0xff1c1a18));
            g.fillEllipse (cx - 39, cy - 39, 78, 78);
            g.setColour (juce::Colour (0xffe6d2aa));
            g.drawEllipse (cx - 39, cy - 39, 78, 78, 3.0f);
            bool dark = sec == 0 || sec == 3 || sec == 6;
            g.setColour (dark ? juce::Colour (0xff141414) : juce::Colours::white);
            for (int t = 0; t < 11; ++t)
            {
                float a = juce::MathConstants<float>::pi * (0.75f + t * 0.15f);
                g.drawLine (cx + 41 * std::cos (a), cy + 41 * std::sin (a),
                            cx + 45 * std::cos (a), cy + 45 * std::sin (a), 2.0f);
            }
            double norm = knobs[idx]->slider.valueToProportionOfLength (
                knobs[idx]->slider.getValue());
            float ang = juce::MathConstants<float>::pi * 0.75f
                      + (float) norm * juce::MathConstants<float>::pi * 1.5f;
            juce::Image& img = (sec == 0 && i == 0) ? knobRed : knobImg;
            if (img.isValid())
            {
                juce::Graphics::ScopedSaveState save (g);
                g.addTransform (juce::AffineTransform::rotation (
                                    ang + juce::MathConstants<float>::halfPi, cx, cy));
                g.drawImage (img, juce::Rectangle<float> (cx - 35, cy - 35, 70, 70),
                             juce::RectanglePlacement::fillDestination);
            }
            if (sec == 0 && i == 0)
            {
                g.setColour (juce::Colour (0xff0a0a0c));
                g.drawLine (cx, cy, cx + 29 * std::cos (ang),
                            cy + 29 * std::sin (ang), 6.0f);
                g.fillEllipse (cx - 6, cy - 6, 12, 12);
            }
            g.setColour (dark ? juce::Colour (0xff141414) : juce::Colours::white);
            g.drawText (shortLabels[idx], (int) cx - 50, (int) cy + 52,
                        100, 18, juce::Justification::centred);
        }
    }
    auto ledVu = [&g] (float cx, float cy, float frac)
    {
        g.setColour (juce::Colour (0xff08080a));
        g.fillRoundedRectangle (cx - 82, cy - 30, 164, 60, 8.0f);
        g.setColour (juce::Colour (0xffe6d2aa));
        g.drawRoundedRectangle (cx - 82, cy - 30, 164, 60, 8.0f, 3.0f);
        for (int i = 0; i < 20; ++i)
        {
            juce::Colour c = i < 13 ? juce::Colour (0xff3cdc5a)
                           : i < 17 ? juce::Colour (0xffffc83c)
                                    : juce::Colour (0xffe63c32);
            if (i / 20.0f > frac) c = c.withMultipliedBrightness (0.2f);
            g.setColour (c);
            g.fillRect (cx - 72 + i * 7.4f, cy - 16, 5.0f, 24.0f);
        }
        g.setColour (juce::Colour (0xfff0e6d2));
        g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 11.0f, juce::Font::bold));
        g.drawText ("-20        -10        -5         0        +3",
                    (int) cx - 78, (int) cy + 12, 156, 14,
                    juce::Justification::centred);
        g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 13.0f, juce::Font::bold));
    };
    ledVu (599, 168, juce::jlimit (0.0f, 1.0f, processor.gr1176.load() / 20.0f));
    ledVu (823, 168, juce::jlimit (0.0f, 1.0f, processor.grLa2a.load() / 20.0f));
    static const float inPos[7][2] = { {78,146},{374,146},{668,596},{823,588},
                                       {1049,588},{1274,588},{1500,588} };
    for (int sec = 0; sec < 7; ++sec)
    {
        float cx = inPos[sec][0], cy = inPos[sec][1];
        bool on = *processor.apvts.getRawParameterValue (
                      "in" + juce::String (sec)) > 0.5f;
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (cx - 14, cy - 10, 28, 28);
        g.setColour (juce::Colour (0xff1c1a18));
        g.fillEllipse (cx - 16, cy - 16, 32, 32);
        g.setColour (juce::Colour (0xffe6d2aa));
        g.drawEllipse (cx - 16, cy - 16, 32, 32, 2.0f);
        g.setColour (on ? juce::Colour (0xffbe1e28) : juce::Colour (0xff4a4a4a));
        g.fillEllipse (cx - 14, cy - 14, 28, 28);
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 10.0f, juce::Font::bold));
        g.drawText ("IN", (int) cx - 14, (int) cy - 6, 28, 12,
                    juce::Justification::centred);
    }
}

void InnocenziVoiceStripAudioProcessorEditor::resized()
{
    float scaleF = (float) getWidth() / 1650.0f;
    auto SB = [scaleF] (juce::Rectangle<int> r) { return juce::Rectangle<float> (r.getX()*scaleF, r.getY()*scaleF, r.getWidth()*scaleF, r.getHeight()*scaleF).toNearestInt(); };
    presetClean.setBounds (SB (juce::Rectangle<int> (1400, 36, 110, 40)));
    presetGrunge.setBounds (SB (juce::Rectangle<int> (1240, 36, 150, 40)));
    presetIntimate.setBounds (SB (juce::Rectangle<int> (1110, 36, 120, 40)));
    static const float secX[7][2] = { {35,261},{261,487},{487,711},{711,936},
                                      {936,1162},{1162,1386},{1386,1615} };
    size_t idx = 0;
    for (int sec = 0; sec < 7; ++sec)
    {
        static const int inPos[7][2] = { {78,146},{374,146},{668,596},{823,588},
                                         {1049,588},{1274,588},{1500,588} };
        inButtons[sec].setBounds (SB (juce::Rectangle<int> (
            inPos[sec][0] - 18, inPos[sec][1] - 18, 36, 36)));
        int count = sectionKnobCounts[sec];
        float cxSec = (secX[sec][0] + secX[sec][1]) * 0.5f;
        int rows = sec == 0 ? count : (count + 1) / 2;
        float top = sec == 0 ? 245.0f : 375.0f - (rows - 1) * 58.0f;
        for (int i = 0; i < count && idx < knobs.size(); ++i, ++idx)
        {
            float cx, cy;
            if (sec == 0) { cx = cxSec; cy = top + i * 150.0f; }
            else
            {
                int row = i / 2;
                bool pair = (i + 1 < count) || (i % 2 == 1);
                cx = pair ? cxSec + (i % 2 == 0 ? -54.0f : 54.0f) : cxSec;
                cy = top + row * 116.0f;
            }
            knobs[idx]->slider.setBounds (SB (juce::Rectangle<int> (
                (int) cx - 50, (int) cy - 50, 100, 100)));
            knobs[idx]->label.setBounds (SB (juce::Rectangle<int> (
                (int) cx - 70, (int) cy + 54, 140, 20)));
        }
    }
}

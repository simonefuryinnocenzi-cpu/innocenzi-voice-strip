#include "PluginEditor.h"

StripLookAndFeel::StripLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, juce::Colour (0xffcccccc));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2a2e));
    setColour (juce::TextButton::textColourOffId, juce::Colours::white);
}

void StripLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle,
                                         float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height)
                      .reduced (6.0f);
    float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour (juce::Colour (0xff2b2118));
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2, radius * 2);
    g.setColour (juce::Colour (0xffc9a86a));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2, radius * 2, 1.5f);

    juce::Path arc;
    arc.addCentredArc (centre.x, centre.y, radius + 3.0f, radius + 3.0f, 0.0f,
                       rotaryStartAngle, angle, true);
    g.setColour (juce::Colour (0xffd8432b));
    g.strokePath (arc, juce::PathStrokeType (3.0f));

    juce::Path pointer;
    pointer.addRectangle (-1.6f, -radius + 4.0f, 3.2f, radius * 0.55f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle)
                                .translated (centre.x, centre.y));
    g.setColour (juce::Colour (0xfff2e4c4));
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
    for (auto& def : knobDefs)
    {
        auto knob = std::make_unique<Knob>();
        knob->section = def.section;
        knob->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
        knob->slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        knob->label.setText (def.label, juce::dontSendNotification);
        knob->label.setJustificationType (juce::Justification::centred);
        knob->label.setFont (juce::Font (13.0f, juce::Font::bold));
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

void InnocenziVoiceStripAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Warm analog panel
    g.fillAll (juce::Colour (0xff1d1712));
    g.setColour (juce::Colour (0xff2a2019));
    g.fillRoundedRectangle (getLocalBounds().reduced (6).toFloat(), 14.0f);
    g.setColour (juce::Colour (0xffc9a86a));
    g.drawRoundedRectangle (getLocalBounds().reduced (6).toFloat(), 14.0f, 2.0f);

    // Corner screws
    for (auto p : { juce::Point<int> (26, 26), { getWidth() - 26, 26 },
                    { 26, getHeight() - 26 }, { getWidth() - 26, getHeight() - 26 } })
    {
        g.setColour (juce::Colour (0xff8a7a5c));
        g.fillEllipse ((float) p.x - 8, (float) p.y - 8, 16, 16);
        g.setColour (juce::Colour (0xff3a2f22));
        g.drawLine ((float) p.x - 6, (float) p.y + 3, (float) p.x + 6, (float) p.y - 3, 2.5f);
    }

    g.setColour (juce::Colour (0xfff2e4c4));
    g.setFont (juce::Font (32.0f, juce::Font::bold));
    g.drawText ("INNOCENZI", 36, 22, 420, 40, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffd8432b));
    g.setFont (juce::Font (20.0f, juce::Font::bold));
    g.drawText ("VOICE STRIP", 38, 62, 420, 28, juce::Justification::centredLeft);

    // ---- Analog VU meter with needle ----
    auto vu = vuBounds.toFloat();
    g.setColour (juce::Colour (0xfff6ead0));
    g.fillRoundedRectangle (vu, 10.0f);
    g.setColour (juce::Colour (0xff8a7a5c));
    g.drawRoundedRectangle (vu, 10.0f, 3.0f);
    auto pivot = juce::Point<float> (vu.getCentreX(), vu.getBottom() - 14.0f);
    float radiusX = vu.getWidth() * 0.44f;
    float radiusY = vu.getHeight() - 34.0f;
    auto vuPoint = [&] (float ang, float shrink)
    {
        return pivot + juce::Point<float> (std::cos (ang) * (radiusX - shrink),
                                           -std::sin (ang) * (radiusY - shrink * 0.55f));
    };
    const float marks[] = { -20, -10, -7, -5, -3, -1, 0, 3 };
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    for (float m : marks)
    {
        float t = juce::jlimit (0.0f, 1.0f, (m + 20.0f) / 23.0f);
        float ang = juce::MathConstants<float>::pi * (0.78f - t * 0.56f);
        auto p1 = vuPoint (ang, 0.0f);
        auto p2 = vuPoint (ang, 14.0f);
        g.setColour (m >= 0 ? juce::Colour (0xffc02818) : juce::Colour (0xff3a2f22));
        g.drawLine (p1, p2, 2.5f);
        auto tp = vuPoint (ang, 34.0f);
        g.drawText (juce::String ((int) m), (int) tp.x - 16, (int) tp.y - 9, 32, 18,
                    juce::Justification::centred);
    }
    g.setColour (juce::Colour (0xff3a2f22));
    g.setFont (juce::Font (15.0f, juce::Font::bold));
    g.drawText ("VU", (int) vu.getCentreX() - 30, (int) vu.getY() + 8, 60, 20,
                juce::Justification::centred);
    // needle with ballistics
    float targetDb = processor.outputDb.load();
    vuDisplayDb += (targetDb - vuDisplayDb) * (targetDb > vuDisplayDb ? 0.45f : 0.12f);
    float t = juce::jlimit (0.0f, 1.0f, (vuDisplayDb + 20.0f) / 23.0f);
    float ang = juce::MathConstants<float>::pi * (0.78f - t * 0.56f);
    auto tip = vuPoint (ang, 6.0f);
    g.setColour (juce::Colour (0xffc02818));
    g.drawLine (pivot, tip, 3.0f);
    g.setColour (juce::Colour (0xff2b2118));
    g.fillEllipse (pivot.x - 8, pivot.y - 8, 16, 16);

    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (124);
    area.removeFromBottom (52);
    int sectionWidth = area.getWidth() / 6;
    static const juce::uint32 accents[] = { 0xff3f6d8e, 0xff8e3f3f, 0xffb8860b,
                                            0xff4a7a4a, 0xffd8432b, 0xff6a5a8e };
    g.setFont (juce::Font (16.0f, juce::Font::bold));
    for (int sIdx = 0; sIdx < 6; ++sIdx)
    {
        auto sec = area.withX (area.getX() + sIdx * sectionWidth)
                       .withWidth (sectionWidth - 8);
        g.setColour (juce::Colour (0xff241b14));
        g.fillRoundedRectangle (sec.toFloat(), 10.0f);
        g.setColour (juce::Colour (accents[sIdx]));
        g.drawRoundedRectangle (sec.toFloat(), 10.0f, 2.0f);
        g.fillRect (sec.getX() + 14, sec.getY() + 34, sec.getWidth() - 28, 3);
        g.setColour (juce::Colour (0xfff2e4c4));
        g.drawText (sectionNames[sIdx], sec.getX(), sec.getY() + 8,
                    sec.getWidth(), 24, juce::Justification::centred);
    }

    // Gain reduction readout
    auto meter = meterBounds;
    g.setColour (juce::Colour (0xff241b14));
    g.fillRoundedRectangle (meter.toFloat(), 6.0f);
    float gr = juce::jlimit (0.0f, 20.0f, -(processor.gr1176Db.load() + processor.grLa2aDb.load() + processor.grLimiterDb.load()));
    auto filled = meter.withWidth ((int) (meter.getWidth() * gr / 20.0f));
    g.setColour (juce::Colour (0xffd8432b));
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
        int cellW = sec.getWidth() / cols;
        int cellH = sec.getHeight() / rows;
        auto cell = juce::Rectangle<int> (sec.getX() + (idx % cols) * cellW,
                                          sec.getY() + (idx / cols) * cellH,
                                          cellW, cellH).reduced (6);
        k->label.setBounds (cell.removeFromTop (20));
        k->slider.setBounds (cell);
    }
}

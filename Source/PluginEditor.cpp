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

    g.setColour (juce::Colour (0xff3a3a40));
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2, radius * 2);
    g.setColour (juce::Colour (0xff55555e));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2, radius * 2, 1.5f);

    juce::Path arc;
    arc.addCentredArc (centre.x, centre.y, radius + 3.0f, radius + 3.0f, 0.0f,
                       rotaryStartAngle, angle, true);
    g.setColour (juce::Colour (0xffc82828));
    g.strokePath (arc, juce::PathStrokeType (3.0f));

    juce::Path pointer;
    pointer.addRectangle (-1.6f, -radius + 4.0f, 3.2f, radius * 0.55f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle)
                                .translated (centre.x, centre.y));
    g.setColour (juce::Colours::white);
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
    { "limIn", "Input", 4 }, { "ceiling", "Ceiling", 4 },
    { "limRel", "Release", 4 },
};
static const char* sectionNames[] = { "NEVE EQ", "1176", "LA-2A", "DE-ESSER", "LIMITER" };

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
        knob->label.setFont (juce::FontOptions (13.0f, juce::Font::bold));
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

    setSize (1280, 580);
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
        {"deess",40},{"deessRange",8},{"limIn",0},{"ceiling",-0.3f}};
    static const V grunge[] = {
        {"input",2},{"hpf",90},{"low",2},{"midFreq",3200},{"mid",3},{"high",3},{"drive",55},
        {"fetIn",8},{"fetAtt",0.08f},{"fetRel",120},{"fetRatio",4},{"fetOut",-4},
        {"laPeak",55},{"laGain",14},{"laMode",0},
        {"deess",55},{"deessRange",10},{"limIn",2},{"ceiling",-0.5f}};
    static const V intimate[] = {
        {"input",0},{"hpf",60},{"low",2},{"mid",-2},{"high",3},{"drive",15},
        {"fetIn",-2},{"fetAtt",0.5f},{"fetRel",400},{"fetRatio",0},{"fetOut",0},
        {"laPeak",45},{"laGain",12},{"laMode",0},
        {"deess",35},{"deessRange",6},{"limIn",0},{"ceiling",-1.0f}};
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
    g.fillAll (juce::Colour (0xff17171a));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (30.0f, juce::Font::bold));
    g.drawText ("INNOCENZI  VOICE STRIP", 24, 14, 600, 38,
                juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffc82828));
    g.fillRect (24, 56, getWidth() - 48, 3);

    auto area = getLocalBounds().reduced (16);
    area.removeFromTop (64);
    area.removeFromBottom (52);
    int sectionWidth = area.getWidth() / 5;
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    for (int s = 0; s < 5; ++s)
    {
        auto sec = area.withX (area.getX() + s * sectionWidth)
                       .withWidth (sectionWidth - 8);
        g.setColour (juce::Colour (0xff202024));
        g.fillRoundedRectangle (sec.toFloat(), 10.0f);
        g.setColour (juce::Colour (0xffaaaaaa));
        g.drawText (sectionNames[s], sec.getX(), sec.getY() + 8,
                    sec.getWidth(), 22, juce::Justification::centred);
    }

    // Gain reduction meter
    auto meter = meterBounds;
    g.setColour (juce::Colour (0xff2a2a2e));
    g.fillRoundedRectangle (meter.toFloat(), 4.0f);
    float gr = juce::jlimit (0.0f, 20.0f, -(processor.gr1176Db.load() + processor.grLa2aDb.load() + processor.grLimiterDb.load()));
    auto filled = meter.withWidth ((int) (meter.getWidth() * gr / 20.0f));
    g.setColour (juce::Colour (0xffc82828));
    g.fillRoundedRectangle (filled.toFloat(), 4.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("GR 1176 " + juce::String (processor.gr1176Db.load(), 1) + " dB   LA-2A " + juce::String (processor.grLa2aDb.load(), 1) + " dB   LIM " + juce::String (processor.grLimiterDb.load(), 1) + " dB",
                meter.getX() + 8, meter.getY(), 520, meter.getHeight(),
                juce::Justification::centredLeft);
}

void InnocenziVoiceStripAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16);
    auto top = area.removeFromTop (64);
    presetClean.setBounds (top.removeFromRight (110).reduced (4, 14));
    presetGrunge.setBounds (top.removeFromRight (140).reduced (4, 14));
    presetIntimate.setBounds (top.removeFromRight (110).reduced (4, 14));

    auto bottom = area.removeFromBottom (52);
    meterBounds = bottom.reduced (0, 14);

    int sectionWidth = area.getWidth() / 5;
    int counters[5] = { 0, 0, 0, 0, 0 };
    int totals[5] = { 0, 0, 0, 0, 0 };
    for (auto& k : knobs) totals[k->section]++;

    for (auto& k : knobs)
    {
        int s = k->section;
        int idx = counters[s]++;
        int cols = 2;
        int rows = (totals[s] + cols - 1) / cols;
        auto sec = area.withX (area.getX() + s * sectionWidth)
                       .withWidth (sectionWidth - 8);
        sec.removeFromTop (38);
        int cellW = sec.getWidth() / cols;
        int cellH = sec.getHeight() / rows;
        auto cell = juce::Rectangle<int> (sec.getX() + (idx % cols) * cellW,
                                          sec.getY() + (idx / cols) * cellH,
                                          cellW, cellH).reduced (6);
        k->label.setBounds (cell.removeFromTop (20));
        k->slider.setBounds (cell);
    }
}

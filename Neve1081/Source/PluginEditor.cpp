#include "PluginEditor.h"
#include <cmath>

namespace
{
struct Def { const char* id; const char* label; int x, y, r; juce::uint32 colour; bool stepped; };
const Def defs[] = {
    { "gain",     "GAIN dB",     130, 195, 62, 0xff1f7fc4, true  },
    { "impedance","IMPEDANCE",   330, 175, 42, 0xff9a9a9a, true  },
    { "output",   "OUTPUT dB",   450, 175, 42, 0xff232323, false },
    { "highFreq", "HIGH FREQ",   140, 390, 44, 0xff1f7fc4, true  },
    { "highGain", "HIGH GAIN",   360, 390, 44, 0xff1f7fc4, false },
    { "hmFreq",   "HI-MID FREQ", 140, 518, 44, 0xff9a9a9a, true  },
    { "hmGain",   "HI-MID GAIN", 360, 518, 44, 0xff9a9a9a, false },
    { "lmFreq",   "LO-MID FREQ", 140, 646, 44, 0xff1f7fc4, true  },
    { "lmGain",   "LO-MID GAIN", 360, 646, 44, 0xff1f7fc4, false },
    { "lowFreq",  "LOW FREQ",    140, 774, 44, 0xff232323, true  },
    { "lowGain",  "LOW GAIN",    360, 774, 44, 0xff232323, false },
    { "hpFreq",   "HI-PASS",     110, 905, 40, 0xff9a9a9a, true  },
    { "lpFreq",   "LO-PASS",     260, 905, 40, 0xff1f7fc4, true  },
};
} // namespace

Innocenzi1081Editor::Innocenzi1081Editor (Innocenzi1081Processor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    for (auto& def : defs)
    {
        auto k = std::make_unique<Knob>();
        k->x = def.x; k->y = def.y; k->r = def.r;
        k->colour = juce::Colour (def.colour);
        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 16);
        k->slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        k->slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k->slider.setColour (juce::Slider::rotarySliderFillColourId, k->colour);
        k->label.setText (def.label, juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setFont (juce::Font (13.0f, juce::Font::bold));
        k->label.setColour (juce::Label::textColourId, juce::Colour (0xfff5f2eb));
        addAndMakeVisible (k->slider);
        addAndMakeVisible (k->label);
        k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, def.id, k->slider);
        knobs.push_back (std::move (k));
    }
    auto setupBtn = [this] (juce::ToggleButton& b, const char* text,
                            std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att,
                            const char* id)
    {
        b.setButtonText (text);
        b.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
        b.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffc0271d));
        addAndMakeVisible (b);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, id, b);
    };
    setupBtn (phantomBtn, "+48V", phantomAtt, "phantom");
    setupBtn (hmHiQBtn, "Hi-Q", hmHiQAtt, "hmHiQ");
    setupBtn (lmHiQBtn, "Hi-Q", lmHiQAtt, "lmHiQ");
    setupBtn (eqInBtn, "EQ IN", eqInAtt, "eqIn");
    setResizable (true, true);
    setResizeLimits (260, 490, 780, 1470);
    getConstrainer()->setFixedAspectRatio (520.0 / 980.0);
    setSize (390, 735); // opens at 75%
    startTimerHz (15);
}
Innocenzi1081Editor::~Innocenzi1081Editor() {}

void Innocenzi1081Editor::resized()
{
    setTransform (juce::AffineTransform::scale ((float) getWidth() / 520.0f));
    for (auto& k : knobs)
    {
        k->slider.setBounds (k->x - k->r - 8, k->y - k->r - 8,
                             (k->r + 8) * 2, (k->r + 8) * 2 + 18);
        k->label.setBounds (k->x - 70, k->y + k->r + 14, 140, 18);
    }
    phantomBtn.setBounds (400, 250, 90, 26);
    hmHiQBtn.setBounds (430, 500, 80, 26);
    lmHiQBtn.setBounds (430, 628, 80, 26);
    eqInBtn.setBounds (385, 888, 100, 34);
}

void Innocenzi1081Editor::paint (juce::Graphics& g)
{
    auto bounds = juce::Rectangle<int> (0, 0, 520, 980);
    juce::ColourGradient panel (juce::Colour (0xff263040), 0, 0,
                                juce::Colour (0xff121a26), 0, 980, false);
    g.setGradientFill (panel);
    g.fillRect (bounds);
    g.setColour (juce::Colour (0xffc9a86a));
    g.drawRoundedRectangle (bounds.reduced (6).toFloat(), 14.0f, 3.0f);
    g.setColour (juce::Colour (0xfff5f2eb));
    g.setFont (juce::Font (30.0f, juce::Font::bold));
    g.drawText ("INNOCENZI", 28, 18, 260, 38, juce::Justification::centredLeft);
    g.setFont (juce::Font (46.0f, juce::Font::bold));
    g.drawText ("1081", 380, 12, 120, 52, juce::Justification::centredRight);
    g.setColour (juce::Colour (0xffc9a86a));
    g.setFont (juce::Font (15.0f, juce::Font::bold));
    g.drawText ("MIC / LINE  -  CLASS A/B", 30, 60, 300, 22, juce::Justification::centredLeft);
    g.drawLine (24, 300, 496, 300, 2.0f);
    g.drawLine (24, 852, 496, 852, 2.0f);
    // knob bodies drawn under the (transparent-track) sliders
    for (auto& k : knobs)
    {
        float cx = (float) k->x, cy = (float) k->y, r = (float) k->r;
        for (int i = 0; i <= 20; ++i)
        {
            float a = juce::degreesToRadians (225.0f - i * 13.5f);
            g.setColour (juce::Colours::white.withAlpha (0.7f));
            g.drawLine (cx + std::cos (a) * (r + 8), cy - std::sin (a) * (r + 8),
                        cx + std::cos (a) * (r + 15), cy - std::sin (a) * (r + 15), 2.0f);
        }
        g.setColour (juce::Colour (0xff121214));
        g.fillEllipse (cx - r, cy - r, r * 2, r * 2);
        g.setColour (juce::Colour (0xff96989e));
        g.drawEllipse (cx - r, cy - r, r * 2, r * 2, 3.0f);
        g.setColour (k->colour);
        g.fillEllipse (cx - r + 7, cy - r + 7, (r - 7) * 2, (r - 7) * 2);
    }
    g.setColour (juce::Colour (0xffc9a86a));
    g.setFont (juce::Font (14.0f, juce::Font::bold));
    g.drawText ("INNOCENZI 1081 - CHANNEL AMPLIFIER", 0, 948, 520, 20,
                juce::Justification::centred);
}

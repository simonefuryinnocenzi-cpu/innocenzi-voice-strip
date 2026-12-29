#include "PluginEditor.h"
#include "PanelBlue.h"
#include <cmath>

// Interface modelled on the original 1081 module photo: narrow dark
// panel, red stepped gain knob with MIC/LINE scale, concentric EQ
// knobs (outer ring = switched frequency, inner = gain), HI-Q buttons,
// dark-blue filter knob, square PH / EQ / SOLO buttons at the bottom.
namespace
{
struct Def { const char* id; int cx, cy, r; juce::uint32 colour; };
const Def defs[] = {
    { "gain",     170, 168, 54, 0xffa51923 }, // red gain
    { "highFreq", 170, 375, 62, 0xffcdd0d4 }, // outer rings light grey
    { "highGain", 170, 375, 40, 0xff787c82 }, // inner gains grey
    { "hmFreq",   170, 585, 62, 0xffcdd0d4 },
    { "hmGain",   170, 585, 40, 0xff787c82 },
    { "lmFreq",   170, 800, 62, 0xffcdd0d4 },
    { "lmGain",   170, 800, 40, 0xff787c82 },
    { "lowFreq",  170, 985, 62, 0xffcdd0d4 },
    { "lowGain",  170, 985, 40, 0xff1c2a4a }, // dark blue filter-style inner
};
struct Scale { int cy; const char* labels[12]; int count; };
const Scale scales[] = {
    { 150, {"MIC","-40","-50","-60","-70","-80","-20","-10","0","+10"}, 10 },
    { 360, {"OFF","15","10","6.8","4.7","3.3","OFF"}, 7 },
    { 545, {"OFF","1.5","1.8","2.2","2.7","3.3","3.9","4.7","5.6","6.8","8.2"}, 11 },
    { 790, {"OFF","220","270","330","390","470","560","680","820","1000","1200"}, 11 },
    { 975, {"OFF","33","56","100","180","330"}, 6 },
};
} // namespace

Innocenzi1081Editor::Innocenzi1081Editor (Innocenzi1081Processor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    for (auto& def : defs)
    {
        auto k = std::make_unique<Knob>();
        k->x = def.cx; k->y = def.cy; k->r = def.r;
        k->colour = juce::Colour (def.colour);
        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k->slider.setColour (juce::Slider::rotarySliderFillColourId, k->colour);
        k->slider.setColour (juce::Slider::rotarySliderOutlineColourId,
                             juce::Colour (0xffa0a4aa));
        k->slider.setAlpha (1.0f);
        addAndMakeVisible (k->slider);
        k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, def.id, k->slider);
        knobs.push_back (std::move (k));
    }
    auto setupBtn = [this] (juce::ToggleButton& b, const char* text,
                            std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att,
                            const char* id)
    {
        b.setButtonText (text);
        b.setColour (juce::ToggleButton::textColourId, juce::Colour (0xff1e2228));
        b.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffa51923));
        addAndMakeVisible (b);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, id, b);
    };
    setupBtn (phantomBtn, "PH", phantomAtt, "phantom");
    setupBtn (hmHiQBtn, "HI-Q", hmHiQAtt, "hmHiQ");
    setupBtn (lmHiQBtn, "HI-Q", lmHiQAtt, "lmHiQ");
    setupBtn (eqInBtn, "EQ", eqInAtt, "eqIn");
    setResizable (true, true);
    setResizeLimits (136, 472, 680, 2360); // zoom 40% - 200%
    getConstrainer()->setFixedAspectRatio (340.0 / 1180.0);
    setSize (255, 885); // opens at 75%
    startTimerHz (15);
}
Innocenzi1081Editor::~Innocenzi1081Editor() {}

void Innocenzi1081Editor::resized()
{
    float scaleF = (float) getWidth() / 340.0f;
    auto SB = [scaleF] (juce::Rectangle<int> r) { return juce::Rectangle<float> (r.getX()*scaleF, r.getY()*scaleF, r.getWidth()*scaleF, r.getHeight()*scaleF).toNearestInt(); };
    for (auto& k : knobs)
        k->slider.setBounds (SB (juce::Rectangle<int> (k->x - k->r - 6, k->y - k->r - 6,
                             (k->r + 6) * 2, (k->r + 6) * 2)));
    hmHiQBtn.setBounds (SB (juce::Rectangle<int> (105, 655, 62, 33)));
    lmHiQBtn.setBounds (SB (juce::Rectangle<int> (195, 655, 62, 33)));
    phantomBtn.setBounds (SB (juce::Rectangle<int> (98, 1058, 62, 44))); phantomBtn.setAlpha (0.85f);
    eqInBtn.setBounds (SB (juce::Rectangle<int> (166, 1058, 62, 44))); eqInBtn.setAlpha (0.85f);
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

void Innocenzi1081Editor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 340.0f));
    auto bounds = juce::Rectangle<int> (0, 0, 340, 1180);
    juce::ColourGradient panel (juce::Colour (0xff343e48), 0, 0,
                                juce::Colour (0xff232b34), 0, 1180, false);
    g.setGradientFill (panel);
    g.fillRect (bounds);
    {
        static juce::Image bg = []
        {
            juce::MemoryOutputStream mos;
            juce::Base64::convertFromBase64 (mos, panelBlueBase64);
            return juce::ImageFileFormat::loadFrom (mos.getData(), mos.getDataSize());
        }();
        if (bg.isValid())
            g.drawImage (bg, bounds.toFloat(), juce::RectanglePlacement::fillDestination);
    }
    

    // raised panel bevel: light top/left, shade bottom/right
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawRoundedRectangle (bounds.reduced (3).toFloat(), 10.0f, 2.5f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (bounds.reduced (7).toFloat(), 9.0f, 3.0f);
    // knob drop shadows + extruded side walls (3D depth under sliders)
    for (auto& k : knobs)
    {
        float cx = (float) k->x, cy = (float) k->y, r = (float) k->r;
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.fillEllipse (cx - r + 5, cy - r + 17, r * 2 + 2, r * 2 + 2);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (cx - r + 2, cy - r + 11, r * 2, r * 2);
        for (int i = 13; i >= 1; --i)
        {
            g.setColour (juce::Colour (0xff1e2026));
            g.fillEllipse (cx - r, cy - r + (float) i, r * 2, r * 2);
        }
        juce::ColourGradient dome (k->colour.brighter (0.75f), cx - r * 0.4f, cy - r * 0.6f,
                                   k->colour.darker (0.8f), cx + r * 0.5f, cy + r * 0.7f, false);
        g.setGradientFill (dome);
        g.fillEllipse (cx - r + 7, cy - r + 7, (r - 7) * 2, (r - 7) * 2);
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.fillEllipse (cx - r * 0.5f, cy - r + 10, r * 0.85f, r * 0.4f);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.drawEllipse (cx - r + 3, cy - r + 3, (r - 3) * 2, (r - 3) * 2, 3.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (cx - r + 1, cy - r + 8, (r - 1) * 2, (r - 1) * 2, 3.0f);
    }
    // corner screws
    for (auto pt : { juce::Point<int>(26,26), {314,26}, {26,1154}, {314,1154} })
    {
        g.setColour (juce::Colour (0xff14161a));
        g.fillEllipse ((float) pt.x - 9, (float) pt.y - 9, 18, 18);
        g.setColour (juce::Colour (0xff787d84));
        g.drawEllipse ((float) pt.x - 9, (float) pt.y - 9, 18, 18, 2.0f);
    }
    // N logo badge
    g.setColour (juce::Colour (0xffebebe6));
    g.drawEllipse (34, 40, 36, 36, 3.0f);
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 24.0f, juce::Font::bold));
    g.drawText ("N", 34, 44, 36, 30, juce::Justification::centred);
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 16.0f, juce::Font::bold));
    g.drawText ("dB", 150, 40, 40, 20, juce::Justification::centred);
    g.drawText ("LINE", 282, 205, 50, 18, juce::Justification::centredLeft);
    g.drawText ("kHz", 282, 408, 44, 18, juce::Justification::centredLeft);
    g.drawText ("Hz", 282, 838, 36, 18, juce::Justification::centredLeft);
    // printed scales with dots
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 15.0f, juce::Font::bold));
    for (auto& sc : scales)
    {
        float r = sc.cy == 150 ? 62.0f : 66.0f;
        for (int i = 0; i < sc.count; ++i)
        {
            float a = juce::degreesToRadians (
                225.0f - i * (270.0f / juce::jmax (1, sc.count - 1)));
            float cx = 170.0f, cy = (float) sc.cy;
            g.setColour (juce::Colour (0xffebebe6));
            g.fillEllipse (cx + std::cos (a) * (r + 12) - 3,
                           cy - std::sin (a) * (r + 12) - 3, 6, 6);
            g.drawText (sc.labels[i],
                        (int) (cx + std::cos (a) * (r + 34)) - 26,
                        (int) (cy - std::sin (a) * (r + 34)) - 10,
                        52, 20, juce::Justification::centred);
        }
    }
    // square blank + SOLO buttons (decorative, as on the module)
    for (auto rect : { juce::Rectangle<int>(175,1060,70,44),
                       juce::Rectangle<int>(175,1110,70,44) })
    {
        g.setColour (juce::Colour (0xffe8e8e4));
        g.fillRoundedRectangle (rect.toFloat(), 4.0f);
        g.setColour (juce::Colour (0xff5a5f66));
        g.drawRoundedRectangle (rect.toFloat(), 4.0f, 2.0f);
    }
    g.setColour (juce::Colour (0xff1e2228));
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 16.0f, juce::Font::bold));
    g.drawText ("SOLO", 175, 1122, 70, 20, juce::Justification::centred);
    // ---- veining + wear: brushed streaks, patina, scratches, dust ----
    {
        juce::Random rng (11);
        for (int i = 0; i < 260; ++i) // vertical brushed veins
        {
            float x = rng.nextFloat() * 340.0f;
            float y0 = rng.nextFloat() * 1180.0f;
            float ln = 80.0f + rng.nextFloat() * 440.0f;
            g.setColour (rng.nextBool() ? juce::Colours::white.withAlpha (0.02f + rng.nextFloat() * 0.05f)
                                        : juce::Colours::black.withAlpha (0.03f + rng.nextFloat() * 0.06f));
            g.drawLine (x, y0, x + (rng.nextFloat() - 0.5f) * 12.0f, y0 + ln, 1.0f);
        }
        for (int i = 0; i < 70; ++i) // warm patina blotches
        {
            float x = rng.nextFloat() * 340.0f, y = rng.nextFloat() * 1180.0f;
            float r = 18.0f + rng.nextFloat() * 72.0f;
            g.setColour (juce::Colour (0xff5c4628).withAlpha (0.02f + rng.nextFloat() * 0.04f));
            g.fillEllipse (x - r, y - r * 0.6f, r * 2, r * 1.2f);
        }
        for (int i = 0; i < 220; ++i) // scratches
        {
            float x = rng.nextFloat() * 340.0f, y = rng.nextFloat() * 1180.0f;
            float a = rng.nextFloat() * juce::MathConstants<float>::twoPi;
            float ln = 4.0f + rng.nextFloat() * 38.0f;
            g.setColour (rng.nextBool() ? juce::Colours::white.withAlpha (0.08f + rng.nextFloat() * 0.16f)
                                        : juce::Colours::black.withAlpha (0.08f + rng.nextFloat() * 0.16f));
            g.drawLine (x, y, x + ln * std::cos (a), y + ln * std::sin (a), 1.0f);
        }
        for (int i = 0; i < 2400; ++i) // dust and chips
        {
            g.setColour (rng.nextBool() ? juce::Colour (0xfffffaeb).withAlpha (0.05f + rng.nextFloat() * 0.2f)
                                        : juce::Colours::black.withAlpha (0.05f + rng.nextFloat() * 0.2f));
            g.fillRect (rng.nextFloat() * 340.0f, rng.nextFloat() * 1180.0f, 1.3f, 1.3f);
        }
        for (int i = 0; i < 4; ++i) // rubbed bright edges
        {
            g.setColour (juce::Colour (0xffebe6d7).withAlpha (0.10f - i * 0.02f));
            g.drawRoundedRectangle (bounds.reduced (4 + i).toFloat(), 12.0f, 2.0f);
        }
    }
    g.setColour (juce::Colour (0xffebebe6));
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 18.0f, juce::Font::bold));
    g.drawText ("1081", 30, 1128, 60, 22, juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::Font::getDefaultSerifFontName(), 13.0f, juce::Font::bold));
    g.drawText ("INNOCENZI", 120, 1152, 120, 18, juce::Justification::centred);
}

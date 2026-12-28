#include "PluginEditor.h"
#include <cmath>
InnocenziSootheEditor::InnocenziSootheEditor (InnocenziSootheProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    auto setupKnob = [this] (juce::Slider& s, juce::Label& l, const juce::String& id,
                             std::unique_ptr<SA>& att)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 20);
        s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffffb03c));
        s.setColour (juce::Slider::thumbColourId, juce::Colour (0xffffb03c));
        addAndMakeVisible (s);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible (l);
        att = std::make_unique<SA> (proc.apvts, id, s);
    };
    setupKnob (depth, depthL, "depth", depthA);
    setupKnob (detail, detailL, "detail", detailA);
    setupKnob (mix, mixL, "mix", mixA);
    setupKnob (maxCut, maxCutL, "maxCut", maxCutA);
    setupKnob (tilt, tiltL, "tilt", tiltA);
    setupKnob (attack, attackL, "attack", attackA);
    setupKnob (release, releaseL, "release", releaseA);
    setupKnob (lowFreq, lowFreqL, "lowFreq", lowFreqA);
    setupKnob (highFreq, highFreqL, "highFreq", highFreqA);
    for (auto* b : { &softBtn, &hardBtn, &inBtn, &deltaBtn, &latBtn })
    {
        b->setClickingTogglesState (true);
        b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffffaa28));
        b->setColour (juce::TextButton::textColourOnId, juce::Colours::black);
        addAndMakeVisible (*b);
    }
    inA = std::make_unique<BA> (proc.apvts, "in", inBtn);
    deltaA = std::make_unique<BA> (proc.apvts, "delta", deltaBtn);
    latA = std::make_unique<BA> (proc.apvts, "lowLatency", latBtn);
    auto syncSoft = [this]
    {
        bool soft = proc.apvts.getRawParameterValue ("soft")->load() > 0.5f;
        softBtn.setToggleState (soft, juce::dontSendNotification);
        hardBtn.setToggleState (! soft, juce::dontSendNotification);
    };
    softBtn.onClick = [this, syncSoft]
    {
        if (auto* par = proc.apvts.getParameter ("soft")) par->setValueNotifyingHost (1.0f);
        syncSoft();
    };
    hardBtn.onClick = [this, syncSoft]
    {
        if (auto* par = proc.apvts.getParameter ("soft")) par->setValueNotifyingHost (0.0f);
        syncSoft();
    };
    syncSoft();
    setResizable (true, true);
    setResizeLimits (640, 420, 1470, 930);
    getConstrainer()->setFixedAspectRatio (980.0 / 620.0);
    setSize (833, 527);
    startTimerHz (24);
}
InnocenziSootheEditor::~InnocenziSootheEditor() { stopTimer(); }
void InnocenziSootheEditor::resized()
{
    float s = (float) getWidth() / 980.0f;
    auto R = [s] (int x, int y, int w, int h)
    { return juce::Rectangle<int> ((int)(x*s), (int)(y*s), (int)(w*s), (int)(h*s)); };
    displayArea = R (36, 120, 664, 350);
    depth.setBounds (R (718, 368, 104, 110));   depthL.setBounds (R (718, 352, 104, 20));
    detail.setBounds (R (848, 368, 104, 110));  detailL.setBounds (R (848, 352, 104, 20));
    mix.setBounds (R (718, 488, 104, 110));     mixL.setBounds (R (718, 472, 104, 20));
    maxCut.setBounds (R (560, 488, 104, 0));   maxCutL.setBounds (R (560, 488, 104, 24));
    maxCut.setVisible (false); maxCutL.setVisible (false);
    tilt.setBounds (R (718, 120, 104, 110));    tiltL.setBounds (R (718, 104, 104, 20));
    attack.setBounds (R (848, 120, 104, 110));  attackL.setBounds (R (848, 104, 104, 20));
    release.setBounds (R (848, 244, 104, 110)); releaseL.setBounds (R (848, 228, 104, 20));
    lowFreq.setBounds (R (718, 244, 104, 110)); lowFreqL.setBounds (R (718, 228, 104, 20));
    highFreq.setBounds (R (560, 488, 104, 110)); highFreqL.setBounds (R (560, 472, 104, 20));
    maxCut.setBounds (R (848, 488, 104, 110));  maxCutL.setBounds (R (848, 472, 104, 20));
    maxCut.setVisible (true); maxCutL.setVisible (true);
    softBtn.setBounds (R (36, 510, 104, 52));
    hardBtn.setBounds (R (152, 510, 104, 52));
    inBtn.setBounds (R (268, 510, 104, 52));
    deltaBtn.setBounds (R (384, 510, 104, 52));
    latBtn.setBounds (R (500, 510, 104, 52));
}
void InnocenziSootheEditor::paint (juce::Graphics& g)
{
    float s = (float) getWidth() / 980.0f;
    g.addTransform (juce::AffineTransform::scale (s));
    auto bounds = juce::Rectangle<int> (0, 0, 980, 620);
    juce::ColourGradient panel (juce::Colour (0xff2a2f3a), 0, 0,
                                juce::Colour (0xff14171f), 0, 620, false);
    g.setGradientFill (panel); g.fillRect (bounds);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawRoundedRectangle (bounds.reduced (6).toFloat(), 18.0f, 3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (bounds.reduced (14).toFloat(), 14.0f, 3.0f);
    // brushed metal veins
    {
        juce::Random brng (9);
        for (int i = 0; i < 900; ++i)
        {
            float x = brng.nextFloat() * 980, y = brng.nextFloat() * 620;
            float ln = 40 + brng.nextFloat() * 260;
            g.setColour (brng.nextBool() ? juce::Colours::white.withAlpha (0.015f + brng.nextFloat()*0.04f)
                                         : juce::Colours::black.withAlpha (0.02f + brng.nextFloat()*0.05f));
            g.drawLine (x, y, x + ln, y, 1.0f);
        }
        // corner screws with slot and highlight
        const float screws[4][2] = {{34,34},{946,34},{34,586},{946,586}};
        for (auto& sc : screws)
        {
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillEllipse (sc[0]-13, sc[1]-11, 28, 28);
            juce::ColourGradient sg (juce::Colour (0xffc8ccd4), sc[0]-10, sc[1]-12,
                                     juce::Colour (0xff3c4048), sc[0]+10, sc[1]+12, false);
            g.setGradientFill (sg);
            g.fillEllipse (sc[0]-13, sc[1]-13, 26, 26);
            g.setColour (juce::Colour (0xff191b20));
            g.drawLine (sc[0]-9, sc[1]+4, sc[0]+9, sc[1]-4, 4.0f);
            g.setColour (juce::Colours::white.withAlpha (0.5f));
            g.fillEllipse (sc[0]-8, sc[1]-10, 10, 7);
        }
        // knob drop shadows + extruded walls (hyper-real depth)
        const float knobs[8][3] = {{770,185,46},{900,185,46},{770,309,46},{900,309,46},
                                   {770,433,46},{900,433,46},{770,553,40},{900,553,40}};
        for (auto& k : knobs)
        {
            g.setColour (juce::Colours::black.withAlpha (0.75f));
            g.fillEllipse (k[0]-k[2]+5, k[1]-k[2]+15, k[2]*2+2, k[2]*2+2);
            for (int i = 12; i >= 1; --i)
            {
                g.setColour (juce::Colour (0xff1c1e24));
                g.fillEllipse (k[0]-k[2], k[1]-k[2]+(float)i, k[2]*2, k[2]*2);
            }
            juce::ColourGradient dome (juce::Colour (0xff6e7684), k[0]-k[2]*0.4f, k[1]-k[2]*0.6f,
                                       juce::Colour (0xff23262e), k[0]+k[2]*0.5f, k[1]+k[2]*0.7f, false);
            g.setGradientFill (dome);
            g.fillEllipse (k[0]-k[2]+4, k[1]-k[2]+4, (k[2]-4)*2, (k[2]-4)*2);
            g.setColour (juce::Colours::white.withAlpha (0.4f));
            g.fillEllipse (k[0]-k[2]*0.5f, k[1]-k[2]+9, k[2]*0.85f, k[2]*0.38f);
        }
    }
    // wear: scratches and dust
    juce::Random rng (5);
    for (int i = 0; i < 160; ++i)
    {
        float x = rng.nextFloat() * 980, y = rng.nextFloat() * 620;
        g.setColour (rng.nextBool() ? juce::Colours::white.withAlpha (0.05f + rng.nextFloat()*0.12f)
                                    : juce::Colours::black.withAlpha (0.06f + rng.nextFloat()*0.14f));
        g.drawLine (x, y, x + 4 + rng.nextFloat()*60, y + (rng.nextFloat()-0.5f)*10, 1.0f);
    }
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (34.0f, juce::Font::bold));
    g.drawText ("INNOCENZI  SOOTHE", 36, 24, 600, 42, juce::Justification::left);
    g.setColour (juce::Colour (0xff96a0af));
    g.setFont (juce::Font (19.0f));
    g.drawText ("Dynamic Resonance Suppressor", 36, 68, 600, 26, juce::Justification::left);
    float worst = proc.maxReductionDb.load();
    g.setColour (juce::Colour (0xffff5a5a));
    g.setFont (juce::Font (22.0f, juce::Font::bold));
    g.drawText ("GR " + juce::String (worst, 1) + " dB", 760, 30, 190, 30, juce::Justification::right);
    // display: band levels (blue) and reduction (red)
    auto disp = juce::Rectangle<float> (36, 120, 664, 350);
    g.setColour (juce::Colour (0xff0c0e14));
    g.fillRoundedRectangle (disp, 12.0f);
    g.setColour (juce::Colour (0xff5a6473));
    g.drawRoundedRectangle (disp, 12.0f, 2.0f);
    const int N = InnocenziSootheProcessor::numBands;
    juce::Path levelPath, redPath;
    for (int i = 0; i < N; ++i)
    {
        float x = disp.getX() + 20 + (disp.getWidth() - 40) * (float) i / (float) (N - 1);
        float lvl = juce::jlimit (-70.0f, 0.0f, proc.bandLevelDb[(size_t)i].load());
        float y = disp.getBottom() - 34 - (lvl + 70.0f) / 70.0f * (disp.getHeight() - 70);
        float red = proc.bandReductionDb[(size_t)i].load();
        float yr = disp.getY() + 26 + juce::jmin (24.0f, -red) / 24.0f * 90.0f;
        if (i == 0) { levelPath.startNewSubPath (x, y); redPath.startNewSubPath (x, yr); }
        else { levelPath.lineTo (x, y); redPath.lineTo (x, yr); }
    }
    g.setColour (juce::Colour (0xff78c8ff).withAlpha (0.25f));
    g.strokePath (levelPath, juce::PathStrokeType (9.0f));
    g.setColour (juce::Colour (0xff78c8ff));
    g.strokePath (levelPath, juce::PathStrokeType (3.0f));
    g.setColour (juce::Colour (0xffff5a5a).withAlpha (0.25f));
    g.strokePath (redPath, juce::PathStrokeType (9.0f));
    g.setColour (juce::Colour (0xffff5a5a));
    g.strokePath (redPath, juce::PathStrokeType (3.0f));
    // glass reflection over display
    {
        juce::Path refl;
        refl.addQuadrilateral (80, 120, 330, 120, 180, 470, 36, 470);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillPath (refl);
        juce::Path refl2;
        refl2.addQuadrilateral (360, 120, 430, 120, 280, 470, 230, 470);
        g.setColour (juce::Colours::white.withAlpha (0.045f));
        g.fillPath (refl2);
    }
    g.setColour (juce::Colour (0xff8c96a5));
    g.setFont (juce::Font (16.0f));
    const char* labs[] = { "100", "500", "1k", "5k", "10k", "16k" };
    for (int i = 0; i < 6; ++i)
        g.drawText (labs[i], 56 + i * 118, 438, 60, 20, juce::Justification::left);
    g.setColour (juce::Colour (0xff96a0af));
    g.setFont (juce::Font (19.0f));
    g.drawText ("grunge-proof your vocal", 640, 524, 310, 26, juce::Justification::right);
}

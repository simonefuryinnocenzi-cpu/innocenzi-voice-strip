#include "PluginEditor.h"
#include "KnobPhoto.h"
#include "PanelSlate.h"
#include <cmath>

// Innocenzi Neural Console, MixWave-style interface like the Pultec:
// black top strip with INPUT/OUTPUT, slate-blue hyperrealistic empty
// shell, two NAM slots (SATURATION / COMPRESSOR) with LOAD + model
// display, EQ / WIDTH / limiter on the right, photographic knobs
// centred and rotating on their exact axis, flat italic lettering,
// no 3D. Design 1200x680, zoom 40%-200%, opens at 80%. Layout v2:
// bigger knobs, sections spread over the full height, value readouts
// and captions filling the free space (Simone's feedback 2027-01-01).
namespace
{
struct KnobDef
{
    const char* id;
    int cx, cy, r;
    const char* label;
    bool labelAbove;
    const char* unit; // "dB", "%", "ms", "" = no readout
};
const KnobDef knobDefs[14] = {
    { "input",     120,  92, 40, "INPUT",   true,  ""   },
    { "output",    1080, 92, 40, "OUTPUT",  true,  ""   },
    { "satDrive",  95,  462, 56, "DRIVE",   false, "dB" },
    { "satMix",    230, 462, 56, "MIX",     false, "%"  },
    { "satLevel",  365, 462, 56, "LEVEL",   false, "dB" },
    { "compDrive", 515, 462, 56, "DRIVE",   false, "dB" },
    { "compMix",   650, 462, 56, "MIX",     false, "%"  },
    { "compLevel", 785, 462, 56, "LEVEL",   false, "dB" },
    { "eqLow",     920, 262, 38, "LOW",     false, "dB" },
    { "eqMid",     1020, 262, 38, "MID",    false, "dB" },
    { "eqHigh",    1120, 262, 38, "HIGH",   false, "dB" },
    { "width",     920, 492, 42, "WIDTH",   false, "%"  },
    { "ceiling",   1020, 492, 42, "CEILING", false, "dB" },
    { "release",   1120, 492, 42, "RELEASE", false, "ms" },
};
const int numKnobs = 14;
const juce::Colour ink { 0xffeef0f2 };
// slot geometry: panel x, display/load/in rows
const int slotX[2] = { 30, 450 };
const int slotW = 400;
} // namespace

InnocenziNeuralConsoleEditor::InnocenziNeuralConsoleEditor (
    InnocenziNeuralConsoleProcessor& p)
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

    for (int i = 0; i < numKnobs; ++i)
    {
        auto& def = knobDefs[i];
        auto k = std::make_unique<Knob>();
        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k->slider.setAlpha (0.0f);
        addAndMakeVisible (k->slider);
        k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, def.id, k->slider);
        knobs.push_back (std::move (k));
    }
    const char* inIds[3] = { "satIn", "compIn", "masterIn" };
    for (int i = 0; i < 3; ++i)
    {
        inBtns[i].setAlpha (0.0f);
        addAndMakeVisible (inBtns[i]);
        inAtts[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, inIds[i], inBtns[i]);
    }
    for (int s = 0; s < 2; ++s)
    {
        loadBtns[s].setAlpha (0.0f);
        addAndMakeVisible (loadBtns[s]);
        loadBtns[s].onClick = [this, s] { chooseModel (s); };
    }

    setResizable (true, true);
    setResizeLimits (480, 272, 2400, 1360); // zoom 40% - 200%
    getConstrainer()->setFixedAspectRatio (1200.0 / 680.0);
    setSize (960, 544); // opens at 80%
    startTimerHz (10);
}

InnocenziNeuralConsoleEditor::~InnocenziNeuralConsoleEditor() {}

void InnocenziNeuralConsoleEditor::chooseModel (int slot)
{
    chooser = std::make_unique<juce::FileChooser> (
        "Scegli una cattura NAM (.nam)",
        juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.nam");
    chooser->launchAsync (juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles,
                          [this, slot] (const juce::FileChooser& fc)
                          {
                              auto file = fc.getResult();
                              if (file == juce::File())
                                  return;
                              juce::String error;
                              if (processor.loadModel (slot, file, error))
                                  statusText.clear();
                              else
                                  statusText = "Errore: " + error;
                              repaint();
                          });
}

void InnocenziNeuralConsoleEditor::resized()
{
    float scaleF = (float) getWidth() / 1200.0f;
    auto SB = [scaleF] (juce::Rectangle<int> r)
    {
        return juce::Rectangle<float> (r.getX() * scaleF, r.getY() * scaleF,
                                       r.getWidth() * scaleF, r.getHeight() * scaleF)
            .toNearestInt();
    };
    for (int i = 0; i < numKnobs; ++i)
    {
        auto& def = knobDefs[i];
        knobs[(size_t) i]->slider.setBounds (
            SB (juce::Rectangle<int> (def.cx - def.r - 8, def.cy - def.r - 8,
                                      (def.r + 8) * 2, (def.r + 8) * 2)));
    }
    for (int s = 0; s < 2; ++s)
    {
        loadBtns[s].setBounds (SB (juce::Rectangle<int> (slotX[s], 284, 160, 46)));
        inBtns[s].setBounds (SB (juce::Rectangle<int> (slotX[s] + slotW - 110, 284, 110, 46)));
    }
    inBtns[2].setBounds (SB (juce::Rectangle<int> (965, 612, 110, 46)));
}

void InnocenziNeuralConsoleEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / 1200.0f));
    if (panelImage.isValid())
        g.drawImage (panelImage, juce::Rectangle<float> (0, 0, 1200, 680));
    else
    {
        g.setColour (juce::Colour (0xff4a5a68));
        g.fillRect (0, 0, 1200, 680);
        g.setColour (juce::Colour (0xff14181c));
        g.fillRect (0, 0, 1200, 140);
    }

    const int screws[4][2] = { { 26, 26 }, { 1174, 26 }, { 26, 654 }, { 1174, 654 } };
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
    g.drawLine (440, 175, 440, 650, 2.0f);
    g.drawLine (860, 175, 860, 650, 2.0f);
    g.setColour (ink.withAlpha (0.28f));
    g.drawLine (880, 388, 1160, 388, 2.0f);

    g.setColour (ink);
    g.setFont (juce::Font (40.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("Innocenzi", juce::Rectangle<int> (400, 34, 400, 48),
                juce::Justification::centred);
    g.setFont (juce::Font (19.0f));
    g.setColour (juce::Colour (0xffc8ced4));
    g.drawText ("NEURAL CONSOLE \xc2\xb7 NAM MIXING",
                juce::Rectangle<int> (350, 88, 500, 28), juce::Justification::centred);

    g.setColour (ink);
    g.setFont (juce::Font (28.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("SATURATION", juce::Rectangle<int> (slotX[0], 134, slotW, 36),
                juce::Justification::centred);
    g.drawText ("COMPRESSOR", juce::Rectangle<int> (slotX[1], 134, slotW, 36),
                juce::Justification::centred);
    g.drawText ("EQ", juce::Rectangle<int> (870, 134, 300, 36),
                juce::Justification::centred);
    g.setFont (juce::Font (22.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("WIDTH \xc2\xb7 LIMITER", juce::Rectangle<int> (870, 400, 300, 30),
                juce::Justification::centred);

    // slot displays, LOAD and IN buttons
    const char* inIds[2] = { "satIn", "compIn" };
    for (int s = 0; s < 2; ++s)
    {
        int x = slotX[s];
        g.setColour (juce::Colour (0xff10141a));
        g.fillRoundedRectangle ((float) x, 212, (float) slotW, 58, 8);
        g.setColour (juce::Colour (0xff3c4652));
        g.drawRoundedRectangle ((float) x, 212, (float) slotW, 58, 8, 2.0f);
        auto name = processor.getModelName (s);
        g.setColour (name.isEmpty() ? juce::Colour (0xff8c949c)
                                    : juce::Colour (0xff9fd8a8));
        g.setFont (juce::Font (21.0f, juce::Font::bold));
        g.drawText (name.isEmpty() ? "nessun modello .nam" : name,
                    juce::Rectangle<int> (x + 12, 219, slotW - 24, 26),
                    juce::Justification::centred);
        g.setFont (juce::Font (15.0f));
        g.setColour (juce::Colour (0xffa8b2bc));
        g.drawText (processor.getModelInfo (s),
                    juce::Rectangle<int> (x + 12, 246, slotW - 24, 20),
                    juce::Justification::centred);

        g.setColour (juce::Colour (0xff181c22));
        g.fillRoundedRectangle ((float) x, 284, 160, 46, 8);
        g.setColour (ink);
        g.setFont (juce::Font (20.0f, juce::Font::bold));
        g.drawText ("LOAD .nam", juce::Rectangle<int> (x, 284, 160, 46),
                    juce::Justification::centred);

        bool inOn = processor.apvts.getRawParameterValue (inIds[s])->load() > 0.5f;
        g.setColour (juce::Colour (0xff181c22));
        g.fillRoundedRectangle ((float) (x + slotW - 110), 284, 110, 46, 8);
        g.setColour (inOn ? ink : juce::Colour (0xff8c949c));
        g.drawText ("IN", juce::Rectangle<int> (x + slotW - 110, 284, 110, 46),
                    juce::Justification::centred);
        g.setColour (inOn ? juce::Colour (0xffcd2a20) : juce::Colour (0xff5e403c));
        g.fillEllipse ((float) (x + slotW - 152), 295, 24, 24);
    }

    g.setColour (juce::Colour (0xffc4ccd4));
    g.setFont (juce::Font (17.0f, juce::Font::italic));
    g.drawText ("cattura .nam \xc2\xb7 colore e saturazione",
                juce::Rectangle<int> (slotX[0], 604, slotW, 24), juce::Justification::centred);
    g.drawText ("cattura .nam \xc2\xb7 compressione ottica",
                juce::Rectangle<int> (slotX[1], 604, slotW, 24), juce::Justification::centred);

    if (statusText.isNotEmpty())
    {
        g.setColour (juce::Colour (0xffff9a8a));
        g.setFont (juce::Font (17.0f));
        g.drawText (statusText, juce::Rectangle<int> (300, 120, 600, 24),
                    juce::Justification::centred);
    }

    // master IN + power lamp
    bool masterOn = processor.apvts.getRawParameterValue ("masterIn")->load() > 0.5f;
    g.setColour (juce::Colour (0xff181c22));
    g.fillRoundedRectangle (965, 612, 110, 46, 8);
    g.setColour (masterOn ? ink : juce::Colour (0xff8c949c));
    g.setFont (juce::Font (20.0f, juce::Font::bold));
    g.drawText ("IN", juce::Rectangle<int> (965, 612, 110, 46),
                juce::Justification::centred);
    g.setColour (masterOn ? juce::Colour (0xffcd2a20) : juce::Colour (0xff5e403c));
    g.fillEllipse (928, 623, 24, 24);
    g.setColour (ink);
    g.setFont (juce::Font (17.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("POWER", juce::Rectangle<int> (1075, 623, 90, 24),
                juce::Justification::centred);

    // knobs: photographic sprite rotated about its exact centre,
    // white pointer aligned, slider bounds centred on the same point.
    for (int i = 0; i < numKnobs; ++i)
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
        for (int t = 0; t < 11; ++t)
        {
            float a = juce::MathConstants<float>::pi * (-1.25f + 0.15f * (float) t);
            g.drawLine (cx + (r + 4) * std::cos (a), cy + (r + 4) * std::sin (a),
                        cx + (r + 10) * std::cos (a), cy + (r + 10) * std::sin (a), 2.0f);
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
        g.setFont (juce::Font (20.0f, juce::Font::bold | juce::Font::italic));
        float ly = def.labelAbove ? cy - r - 42 : cy + r + 16;
        g.drawText (def.label, juce::Rectangle<float> (cx - 90, ly, 180, 26),
                    juce::Justification::centred);
        if (def.unit[0] != '\0')
        {
            double v = knobs[(size_t) i]->slider.getValue();
            juce::String txt = juce::String (def.unit) == "dB"
                ? juce::String::formatted ("%+.1f dB", v)
                : juce::String::formatted ("%.0f %s", v, def.unit);
            g.setColour (juce::Colour (0xffbec6ce));
            g.setFont (juce::Font (16.0f));
            g.drawText (txt, juce::Rectangle<float> (cx - 90, ly + 28, 180, 22),
                        juce::Justification::centred);
        }
    }
}

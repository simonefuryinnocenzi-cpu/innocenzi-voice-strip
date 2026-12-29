#include "PluginEditor.h"
InnocenziTabToMidiEditor::InnocenziTabToMidiEditor (InnocenziTabToMidiProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    tabBox.setMultiLine (true);
    tabBox.setReturnKeyStartsNewLine (true);
    tabBox.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 15.0f, juce::Font::plain));
    tabBox.setText ("G|--------5---7---|\nD|----5-----------|\nA|--7-------------|\nE|----------------|");
    addAndMakeVisible (tabBox);
    bpmSlider.setRange (40, 240, 1);
    bpmSlider.setValue (100);
    bpmSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 22);
    addAndMakeVisible (bpmSlider);
    exportButton.onClick = [this] { exportMidi(); };
    addAndMakeVisible (exportButton);
    statusLabel.setText ("Incolla una tab di basso (G D A E) e esporta", juce::dontSendNotification);
    statusLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (statusLabel);
    setResizable (true, true);
    setResizeLimits (520, 360, 1400, 900);
    setSize (760, 520);
}
void InnocenziTabToMidiEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff8e1f24));
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (24.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("Innocenzi Tab to MIDI", 24, 14, 500, 32, juce::Justification::centredLeft);
    g.setFont (juce::Font (15.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("BPM", 24, 452, 52, 24, juce::Justification::centredLeft);
}
void InnocenziTabToMidiEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (44);
    tabBox.setBounds (area.removeFromTop (area.getHeight() - 92));
    area.removeFromTop (12);
    auto row = area.removeFromTop (36);
    row.removeFromLeft (56);
    bpmSlider.setBounds (row.removeFromLeft (300));
    exportButton.setBounds (row.removeFromLeft (170).reduced (8, 2));
    statusLabel.setBounds (area.removeFromTop (28));
}
void InnocenziTabToMidiEditor::exportMidi()
{
    auto lines = juce::StringArray::fromLines (tabBox.getText());
    // open string MIDI notes for bass G D A E (top to bottom in tab)
    static const int openNotes[4] = { 43, 38, 33, 28 };
    struct Note { int tick; int pitch; };
    std::vector<Note> notes;
    int stringIndex = 0;
    for (auto line : lines)
    {
        auto trimmed = line.trim();
        if (trimmed.isEmpty()) continue;
        int bar = trimmed.indexOfChar ('|');
        juce::String body = bar >= 0 ? trimmed.substring (bar + 1) : trimmed;
        if (stringIndex < 4)
        {
            for (int i = 0; i < body.length(); ++i)
            {
                if (juce::CharacterFunctions::isDigit (body[i]))
                {
                    int fret = body.substring (i).getIntValue();
                    int digits = juce::String (fret).length();
                    notes.push_back ({ i * 240, openNotes[stringIndex] + fret });
                    i += digits - 1;
                }
            }
        }
        ++stringIndex;
        if (stringIndex >= 4) stringIndex = 0;
    }
    if (notes.empty())
    {
        statusLabel.setText ("Nessuna nota trovata nella tab", juce::dontSendNotification);
        return;
    }
    std::sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.tick < b.tick; });
    juce::MidiMessageSequence seq;
    for (auto& n : notes)
    {
        seq.addEvent (juce::MidiMessage::noteOn (1, n.pitch, (juce::uint8) 100), n.tick);
        seq.addEvent (juce::MidiMessage::noteOff (1, n.pitch), n.tick + 220);
    }
    seq.updateMatchedPairs();
    juce::MidiFile file;
    file.setTicksPerQuarterNote (960);
    juce::MidiMessageSequence tempo;
    tempo.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / bpmSlider.getValue())), 0);
    file.addTrack (tempo);
    file.addTrack (seq);
    chooser = std::make_unique<juce::FileChooser> ("Salva MIDI", juce::File(), "*.mid");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode
                          | juce::FileBrowserComponent::canSelectFiles,
        [this, file] (const juce::FileChooser& fc)
        {
            auto out = fc.getResult();
            if (out == juce::File()) return;
            juce::FileOutputStream stream (out);
            if (stream.openedOk() && file.writeTo (stream))
                statusLabel.setText ("MIDI esportato: " + out.getFileName(), juce::dontSendNotification);
            else
                statusLabel.setText ("Errore nel salvataggio", juce::dontSendNotification);
        });
}

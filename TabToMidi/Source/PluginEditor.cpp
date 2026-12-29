#include "PanelHyper.h"
#include "LogoInnocenzi.h"
#include "PluginEditor.h"
InnocenziTabToMidiEditor::InnocenziTabToMidiEditor (InnocenziTabToMidiProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    tabBox.setMultiLine (true);
    tabBox.setReturnKeyStartsNewLine (true);
    tabBox.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 15.0f, juce::Font::plain));
    tabBox.setText ("G|--------5---7---|\nD|----5-----------|\nA|--7-------------|\nE|----------------|");
    addAndMakeVisible (tabBox);
    urlBox.setText ("https://");
    urlBox.setFont (juce::Font (14.0f));
    addAndMakeVisible (urlBox);
    downloadButton.onClick = [this] { downloadTab(); };
    searchBox.setText ("James Brown bass tab");
    searchBox.setFont (juce::Font (14.0f));
    addAndMakeVisible (searchBox);
    searchButton.onClick = [this] { searchTabs(); };
    addAndMakeVisible (searchButton);
    resultsList.setModel (this);
    resultsList.setRowHeight (24);
    addAndMakeVisible (resultsList);
    addAndMakeVisible (downloadButton);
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
    {
        juce::MemoryOutputStream mos;
        juce::Base64::convertFromBase64 (mos, panelHyperBase64);
        auto mb = mos.getMemoryBlock();
        auto shell = juce::ImageFileFormat::loadFrom (mb.getData(), mb.getSize());
        if (shell.isValid())
            g.drawImage (shell, getLocalBounds().toFloat(),
                         juce::RectanglePlacement::stretchToFit);
        else
            g.fillAll (juce::Colour (0xff8e1f24));
    }
    {
        juce::MemoryOutputStream mos;
        juce::Base64::convertFromBase64 (mos, logoInnocenziBase64);
        auto mb = mos.getMemoryBlock();
        auto logo = juce::ImageFileFormat::loadFrom (mb.getData(), mb.getSize());
        if (logo.isValid())
            g.drawImage (logo, juce::Rectangle<float> (18, 4, 230, 46),
                         juce::RectanglePlacement::centred);
    }
    g.setFont (juce::Font (26.0f, juce::Font::bold | juce::Font::italic));
    for (int i = 4; i >= 1; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.60f));
        g.drawText ("Tab to MIDI", 258 + i, 12 + i, 320, 36, juce::Justification::centredLeft);
    }
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.drawText ("Tab to MIDI", 258, 11, 320, 36, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffffe9c4));
    g.drawText ("Tab to MIDI", 258, 12, 320, 36, juce::Justification::centredLeft);
    g.setFont (juce::Font (15.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("BPM", 24, 452, 52, 24, juce::Justification::centredLeft);
}
void InnocenziTabToMidiEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (44);
    auto searchRow = area.removeFromTop (36);
    searchBox.setBounds (searchRow.removeFromLeft (searchRow.getWidth() - 170));
    searchButton.setBounds (searchRow.reduced (8, 2));
    area.removeFromTop (8);
    resultsList.setBounds (area.removeFromTop (96));
    area.removeFromTop (8);
    auto urlRow = area.removeFromTop (36);
    urlBox.setBounds (urlRow.removeFromLeft (urlRow.getWidth() - 170));
    downloadButton.setBounds (urlRow.reduced (8, 2));
    area.removeFromTop (8);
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

void InnocenziTabToMidiEditor::downloadTab()
{
    juce::URL url (urlBox.getText().trim());
    if (! url.isWellFormed())
    {
        statusLabel.setText ("Indirizzo non valido", juce::dontSendNotification);
        return;
    }
    statusLabel.setText ("Scarico la tab...", juce::dontSendNotification);
    juce::Thread::launch ([this, url]
    {
        auto text = url.readEntireTextStream (false);
        juce::MessageManager::callAsync ([this, text]
        {
            if (text.isEmpty())
            {
                statusLabel.setText ("Download non riuscito", juce::dontSendNotification);
                return;
            }
            // keep only lines that look like bass tab lines
            juce::StringArray kept;
            for (auto line : juce::StringArray::fromLines (text))
            {
                auto t = line.trim();
                if ((t.startsWithIgnoreCase ("G|") || t.startsWithIgnoreCase ("D|")
                     || t.startsWithIgnoreCase ("A|") || t.startsWithIgnoreCase ("E|"))
                    && t.containsChar ('-'))
                    kept.add (t);
            }
            if (kept.isEmpty())
                statusLabel.setText ("Nessuna tab trovata in quella pagina", juce::dontSendNotification);
            else
            {
                tabBox.setText (kept.joinIntoString ("\n"));
                statusLabel.setText ("Tab scaricata: " + juce::String (kept.size()) + " righe",
                                     juce::dontSendNotification);
            }
        });
    });
}

void InnocenziTabToMidiEditor::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (selected) g.fillAll (juce::Colour (0xffffb84d).withAlpha (0.35f));
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (14.0f, juce::Font::bold | juce::Font::italic));
    g.drawText (resultTitles[row], 8, 0, w - 16, h, juce::Justification::centredLeft);
}
void InnocenziTabToMidiEditor::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < resultUrls.size())
    {
        urlBox.setText (resultUrls[row]);
        downloadTab();
    }
}
void InnocenziTabToMidiEditor::searchTabs()
{
    auto query = searchBox.getText().trim();
    if (query.isEmpty()) return;
    statusLabel.setText ("Cerco tab...", juce::dontSendNotification);
    juce::Thread::launch ([this, query]
    {
        juce::URL url ("https://html.duckduckgo.com/html/?q="
                       + juce::URL::addEscapeChars (query + " bass tab", true));
        auto html = url.readEntireTextStream (false);
        juce::StringArray titles, urls;
        int pos = 0;
        while (true)
        {
            int a = html.indexOf (pos, "result__a");
            if (a < 0) break;
            int href = html.indexOf (a, "href=\"");
            int gt = html.indexOf (a, ">");
            int end = html.indexOf (gt, "</a>");
            if (href < 0 || gt < 0 || end < 0) break;
            auto link = html.substring (href + 6, html.indexOf (href + 6, "\""));
            auto title = html.substring (gt + 1, end).trim();
            if (link.contains ("uddg="))
                link = juce::URL::removeEscapeChars (link.fromFirstOccurrenceOf ("uddg=", false, false)
                                                         .upToFirstOccurrenceOf ("&", false, false));
            if (link.startsWith ("http") && title.isNotEmpty())
            {
                titles.add (title);
                urls.add (link);
            }
            pos = end + 4;
            if (titles.size() >= 12) break;
        }
        juce::MessageManager::callAsync ([this, titles, urls]
        {
            resultTitles = titles;
            resultUrls = urls;
            resultsList.updateContent();
            resultsList.repaint();
            statusLabel.setText (titles.isEmpty() ? "Nessun risultato"
                                                  : "Tocca un risultato per scaricare la tab",
                                 juce::dontSendNotification);
        });
    });
}

#include "PluginProcessor.h"
#include <algorithm>
#include "PluginEditor.h"
#include <cmath>

// First-order ADAA asymmetric tanh (antiderivative log(cosh(k(x+bias)))/k)
static float logCosh (float z)
{
    float a = std::abs (z);
    return a + std::log1p (std::exp (-2.0f * a)) - 0.6931471805599453f;
}
static float asymTanhAdaa (float x, float k, float bias, float& prevX)
{
    float norm = std::tanh (k * (1.0f + bias)) - std::tanh (k * bias);
    float dx = x - prevX;
    float y = (std::abs (dx) < 1.0e-5f || k < 1.0e-4f)
        ? std::tanh (k * (x + bias))
        : (logCosh (k * (x + bias)) - logCosh (k * (prevX + bias))) / (k * dx);
    prevX = x;
    return (y - std::tanh (k * bias)) / juce::jmax (norm, 1.0e-6f);
}

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    using R = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto add = [&layout] (const char* id, const char* name, R range, float def)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, def));
    };
    add ("threshold", "Gate Threshold dB", R (-60, -6, 0.1f), -36);
    add ("sensitivity", "Sensitivity", R (0, 100, 0.1f), 60);
    add ("minNote", "Lowest Note", R (24, 72, 1), 36);
    add ("maxNote", "Highest Note", R (60, 108, 1), 96);
    add ("hold", "Note Hold ms", R (30, 400, 1), 90);
    add ("transpose", "Transpose", R (-24, 24, 1), 0);
    return layout;
}

InnocenziAudioToMidiProcessor::InnocenziAudioToMidiProcessor()
    : AudioProcessor (BusesProperties()
          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", makeLayout())
{
}

bool InnocenziAudioToMidiProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet()
        && ! layouts.getMainInputChannelSet().isDisabled();
}

void InnocenziAudioToMidiProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    preparedBlockSize = juce::jmax (1, samplesPerBlock);
    oversampler.initProcessing ((size_t) preparedBlockSize);
    oversampler.reset();
    monoScratch.setSize (1, preparedBlockSize);
    txLf = hfLp = 0.0f;
    adaaPrev[0] = adaaPrev[1] = adaaPrev[2] = 0.0f;
    ring.assign (4096, 0.0f);
    ringPos = 0;
    sinceAnalysis = 0;
    activeNote = -1;
    candidateNote = -1;
    candidateCount = 0;
    silenceCount = 0;
}

// YIN pitch detection (de Cheveigne & Kawahara), monophonic
float InnocenziAudioToMidiProcessor::detectPitchYin (const std::vector<float>& buf,
                                                     float minFreq, float maxFreq,
                                                     float& confidence)
{
    const int N = (int) buf.size();
    const int maxTau = juce::jmin (N / 2, (int) (sr / minFreq));
    const int minTau = juce::jmax (2, (int) (sr / maxFreq));
    std::vector<float> diff ((size_t) maxTau + 1, 0.0f);
    for (int tau = 1; tau <= maxTau; ++tau)
    {
        float sum = 0.0f;
        for (int i = 0; i + tau < N; ++i)
        {
            float d = buf[(size_t) i] - buf[(size_t) (i + tau)];
            sum += d * d;
        }
        diff[(size_t) tau] = sum;
    }
    // cumulative mean normalised difference
    diff[0] = 1.0f;
    float running = 0.0f;
    for (int tau = 1; tau <= maxTau; ++tau)
    {
        running += diff[(size_t) tau];
        diff[(size_t) tau] = running > 0.0f ? diff[(size_t) tau] * (float) tau / running : 1.0f;
    }
    const float thresh = 0.15f;
    int tauEst = -1;
    for (int tau = minTau; tau <= maxTau; ++tau)
    {
        if (diff[(size_t) tau] < thresh)
        {
            while (tau + 1 <= maxTau && diff[(size_t) (tau + 1)] < diff[(size_t) tau])
                ++tau;
            tauEst = tau;
            break;
        }
    }
    if (tauEst < 0)
    {
        confidence = 0.0f;
        return 0.0f;
    }
    confidence = juce::jlimit (0.0f, 1.0f, 1.0f - diff[(size_t) tauEst]);
    // parabolic interpolation
    float shift = 0.0f;
    if (tauEst > 1 && tauEst < maxTau)
    {
        float a = diff[(size_t) (tauEst - 1)], b = diff[(size_t) tauEst], c = diff[(size_t) (tauEst + 1)];
        float denom = a + c - 2.0f * b;
        if (std::abs (denom) > 1.0e-9f)
            shift = 0.5f * (a - c) / denom;
    }
    return (float) (sr / ((double) tauEst + shift));
}

void InnocenziAudioToMidiProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                  juce::MidiBuffer& midi)
{
    const int numSamples = buffer.getNumSamples();
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const float gateDb = param ("threshold");
    const float sens = param ("sensitivity") / 100.0f;
    const int minNote = (int) param ("minNote");
    const int maxNote = (int) param ("maxNote");
    const int transpose = (int) param ("transpose");
    const int holdSamples = (int) (param ("hold") * 0.001 * sr);

    // --- analogue input stage on the analysis signal (4x oversampled) ---
    if (numSamples > preparedBlockSize)
    {
        preparedBlockSize = numSamples;
        oversampler.initProcessing ((size_t) preparedBlockSize);
        oversampler.reset();
    }
    if (monoScratch.getNumSamples() < numSamples)
        monoScratch.setSize (1, numSamples, false, false, true);
    {
        float* monoData = monoScratch.getWritePointer (0);
        for (int i = 0; i < numSamples; ++i)
        {
            float mono = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                mono += buffer.getSample (ch, i);
            monoData[i] = mono / (float) juce::jmax (1, numCh);
        }
        juce::AudioBuffer<float> monoView (monoScratch.getArrayOfWritePointers(), 1, numSamples);
        auto osBlock = oversampler.processSamplesUp (juce::dsp::AudioBlock<float> (monoView));
        float* os = osBlock.getChannelPointer (0);
        const double osSr = sr * 4.0;
        const float txC = (float) std::exp (-1.0 / (0.00065 * osSr));  // ~245 Hz split
        const float hfC = (float) std::exp (-1.0 / (0.000012 * osSr)); // soft top end
        for (size_t i = 0; i < osBlock.getNumSamples(); ++i)
        {
            float s = os[i];
            // input transformer: LF core saturation first
            txLf = txC * txLf + (1.0f - txC) * s;
            float hf = s - txLf;
            s = asymTanhAdaa (txLf * 1.25f, 0.7f, 0.07f, adaaPrev[0]) * 0.94f
              + asymTanhAdaa (hf, 0.45f, 0.03f, adaaPrev[1]);
            // preamp stage: gentle asymmetric warmth, fundamental emphasis
            s = asymTanhAdaa (s, 0.55f, 0.08f, adaaPrev[2]);
            hfLp = hfC * hfLp + (1.0f - hfC) * s;
            os[i] = s * 0.85f + hfLp * 0.15f;
        }
        auto outBlock = juce::dsp::AudioBlock<float> (monoView);
        oversampler.processSamplesDown (outBlock);
    }
    float peak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        float mono = monoScratch.getSample (0, i);
        peak = juce::jmax (peak, std::abs (mono));
        ring[(size_t) ringPos] = mono;
        ringPos = (ringPos + 1) % (int) ring.size();
    }
    currentLevelDb.store (juce::Decibels::gainToDecibels (peak, -60.0f));

    sinceAnalysis += numSamples;
    const int hop = 256; // finer analysis: catches repeated notes
    if (sinceAnalysis < hop)
        return;
    sinceAnalysis = 0;

    // Timeline from our own sample counter, advanced only while the
    // transport is playing. Logic does not reliably report playhead
    // position to an audio effect, which stacked every note at bar 1.
    // Each press of Play starts a fresh take from zero.
    bool isPlaying = true;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            isPlaying = pos->getIsPlaying();
    if (isPlaying && ! wasPlaying)
    {
        const juce::ScopedLock lock (recordLock);
        recorded.clear();
        noteCount.store (0);
        activeNote = -1;
        currentNote.store (-1);
        sampleCounter = 0.0;
    }
    wasPlaying = isPlaying;
    sampleCounter += numSamples; // always advance: Logic may not report transport state to an effect
    const double nowSec = sampleCounter / sr;
    auto endNote = [&] (int offset)
    {
        if (activeNote >= 0)
        {
            midi.addEvent (juce::MidiMessage::noteOff (1, activeNote), offset);
            const juce::ScopedLock lock (recordLock);
            recorded.push_back ({ activeNote, activeStartSec, nowSec, activeVelocity });
            noteCount.store ((int) recorded.size());
            activeNote = -1;
            currentNote.store (-1);
        }
    };

    const float levelDb = currentLevelDb.load();
    if (levelDb < gateDb)
    {
        silenceCount += hop;
        candidateNote = -1;
        candidateCount = 0;
        if (activeNote >= 0 && silenceCount > holdSamples)
            endNote (0);
        return;
    }
    silenceCount = 0;

    // linearise ring buffer
    std::vector<float> frame (ring.size());
    for (size_t i = 0; i < ring.size(); ++i)
        frame[i] = ring[(ringPos + i) % ring.size()];

    float minFreq = 440.0f * std::pow (2.0f, (minNote - 69) / 12.0f);
    float maxFreq = 440.0f * std::pow (2.0f, (maxNote - 69) / 12.0f);
    float confidence = 0.0f;
    float freq = detectPitchYin (frame, minFreq, maxFreq, confidence);
    const float confNeeded = 0.95f - sens * 0.35f;
    if (freq <= 0.0f || confidence < confNeeded)
        return;

    int note = (int) std::lround (69.0 + 12.0 * std::log2 (freq / 440.0)) + transpose;
    note = juce::jlimit (0, 127, note);
    currentFreq.store (freq);

    if (note == candidateNote)
        ++candidateCount;
    else
    {
        candidateNote = note;
        candidateCount = 1;
    }
    // Repeated-note onset: same pitch re-attacked. A level dip then a
    // sharp rise (tongued trumpet, re-plucked string) re-triggers the note
    // even though the pitch never changed.
    bool onset = false;
    if (activeNote >= 0 && note == activeNote)
    {
        if (levelDb < prevLevelDb - 4.0f)
        {
            dipped = true;
            dipLevelDb = levelDb;
        }
        if (dipped && levelDb > dipLevelDb + 7.0f && nowSec - activeStartSec > 0.07)
            onset = true;
        if (! dipped && levelDb > prevLevelDb + 9.0f && nowSec - activeStartSec > 0.07)
            onset = true;
    }
    prevLevelDb = levelDb;
    // require 2 consistent analyses before switching pitch
    if ((candidateCount >= 2 && note != activeNote) || onset)
    {
        endNote (0);
        activeNote = note;
        activeStartSec = nowSec;
        activeVelocity = juce::jlimit (1, 127,
            (int) juce::jmap (levelDb, gateDb, 0.0f, 40.0f, 127.0f));
        midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) activeVelocity), 0);
        currentNote.store (note);
        dipped = false;
    }
}

void InnocenziAudioToMidiProcessor::clearRecording()
{
    const juce::ScopedLock lock (recordLock);
    recorded.clear();
    noteCount.store (0);
    sampleCounter = 0.0;
}

bool InnocenziAudioToMidiProcessor::exportMidiFile (const juce::File& file, double bpm)
{
    juce::MidiMessageSequence seq;
    {
        const juce::ScopedLock lock (recordLock);
        const double secPerBeat = 60.0 / juce::jmax (20.0, bpm);
        // Clean-up so the export reads as one melodic line, not a stack:
        // sort by start, drop spurious blips, merge same-pitch notes
        // separated by tiny gaps, truncate overlaps (monophonic).
        auto notes = recorded;
        std::sort (notes.begin(), notes.end(),
                   [] (const DetectedNote& a, const DetectedNote& b)
                   { return a.startSec < b.startSec; });
        std::vector<DetectedNote> clean;
        for (auto& n : notes)
        {
            if (n.endSec - n.startSec < 0.045)
                continue; // spurious blip
            if (! clean.empty() && clean.back().note == n.note
                && n.startSec - clean.back().endSec < 0.035)
            {
                clean.back().endSec = juce::jmax (clean.back().endSec, n.endSec);
                continue;
            }
            if (! clean.empty() && clean.back().endSec > n.startSec)
                clean.back().endSec = n.startSec; // monophonic: previous note ends here
            clean.push_back (n);
        }
        double firstSec = clean.empty() ? 0.0 : clean.front().startSec;
        for (auto& n : clean)
        {
            // JUCE MidiFile timestamps are in TICKS, not beats:
            // beats * ticksPerQuarterNote (960). Writing beats directly
            // squashed every note into the first tick at bar 1.
            seq.addEvent (juce::MidiMessage::noteOn (1, n.note, (juce::uint8) n.velocity),
                          (n.startSec - firstSec) / secPerBeat * 960.0);
            seq.addEvent (juce::MidiMessage::noteOff (1, n.note),
                          (juce::jmax (n.startSec + 0.05, n.endSec) - firstSec) / secPerBeat * 960.0);
        }
    }
    seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (20.0, bpm))), 0.0);
    seq.sort();
    seq.updateMatchedPairs();
    juce::MidiFile midi;
    midi.setTicksPerQuarterNote (960);
    midi.addTrack (seq);
    juce::FileOutputStream out (file);
    if (! out.openedOk())
        return false;
    out.setPosition (0);
    out.truncate();
    return midi.writeTo (out);
}

juce::AudioProcessorEditor* InnocenziAudioToMidiProcessor::createEditor()
{
    return new InnocenziAudioToMidiEditor (*this);
}

void InnocenziAudioToMidiProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void InnocenziAudioToMidiProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new InnocenziAudioToMidiProcessor();
}

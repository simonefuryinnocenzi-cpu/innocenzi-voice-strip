#pragma once
#include <cmath>
#include <algorithm>

// Innocenzi Pultec DSP, written in Faust (see Pultec.dsp in this folder)
// and translated here to C++ with the same formulas: RBJ shelves/peak as
// in Faust filters.lib (fi.low_shelf / fi.high_shelf / fi.peak_eq),
// si.smoo parameter smoothing, asymmetric-tanh tube make-up stage.
// Regenerate with: faust -a minimal.cpp Pultec.dsp
// The JUCE wrapper runs this chain at 4x oversampling.
namespace pultec
{

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float x1[2] = {}, x2[2] = {}, y1[2] = {}, y2[2] = {};

    void reset() { x1[0] = x1[1] = x2[0] = x2[1] = y1[0] = y1[1] = y2[0] = y2[1] = 0; }

    void setPeak (double sr, double f, double q, double gainDb)
    {
        f = std::min (f, sr * 0.45);
        double A = std::pow (10.0, gainDb / 40.0);
        double w = 2.0 * 3.141592653589793 * f / sr;
        double alpha = std::sin (w) / (2.0 * q);
        double cw = std::cos (w);
        double a0 = 1.0 + alpha / A;
        b0 = (float) ((1.0 + alpha * A) / a0);
        b1 = (float) ((-2.0 * cw) / a0);
        b2 = (float) ((1.0 - alpha * A) / a0);
        a1 = (float) ((-2.0 * cw) / a0);
        a2 = (float) ((1.0 - alpha / A) / a0);
    }

    void setShelf (double sr, double f, double gainDb, bool high)
    {
        const double q = 0.70710678;
        f = std::min (f, sr * 0.45);
        double A = std::pow (10.0, gainDb / 40.0);
        double w = 2.0 * 3.141592653589793 * f / sr;
        double alpha = std::sin (w) / (2.0 * q);
        double cw = std::cos (w);
        double sq = 2.0 * std::sqrt (A) * alpha;
        double a0, bb0, bb1, bb2, aa1, aa2;
        if (! high)
        {
            bb0 = A * ((A + 1) - (A - 1) * cw + sq);
            bb1 = 2 * A * ((A - 1) - (A + 1) * cw);
            bb2 = A * ((A + 1) - (A - 1) * cw - sq);
            a0  = (A + 1) + (A - 1) * cw + sq;
            aa1 = -2 * ((A - 1) + (A + 1) * cw);
            aa2 = (A + 1) + (A - 1) * cw - sq;
        }
        else
        {
            bb0 = A * ((A + 1) + (A - 1) * cw + sq);
            bb1 = -2 * A * ((A - 1) + (A + 1) * cw);
            bb2 = A * ((A + 1) + (A - 1) * cw - sq);
            a0  = (A + 1) - (A - 1) * cw + sq;
            aa1 = 2 * ((A - 1) - (A + 1) * cw);
            aa2 = (A + 1) - (A - 1) * cw - sq;
        }
        b0 = (float) (bb0 / a0); b1 = (float) (bb1 / a0); b2 = (float) (bb2 / a0);
        a1 = (float) (aa1 / a0); a2 = (float) (aa2 / a0);
    }

    float process (float x, int ch)
    {
        float y = b0 * x + b1 * x1[ch] + b2 * x2[ch] - a1 * y1[ch] - a2 * y2[ch];
        x2[ch] = x1[ch]; x1[ch] = x; y2[ch] = y1[ch]; y1[ch] = y;
        return y;
    }
};

class Dsp
{
public:
    // Knob values exactly as in Pultec.dsp (0..10, selectors stepped).
    struct Params
    {
        int   lowFreqSel = 2;
        float lowBoost = 0, lowAtten = 0;
        int   highFreqSel = 3;
        float highBoost = 0, bandwidth = 5;
        int   highAttenSel = 1;
        float highAtten = 0;
        float drive = 3, output = 5;
    };

    void init (double sampleRate)
    {
        sr = sampleRate;
        reset();
        // si.smoo in Faust: one-pole smoothing, ~5 ms at the 4x rate
        smooCoef = (float) std::exp (-1.0 / (0.005 * sr));
        lfCoef   = (float) (1.0 - std::exp (-2.0 * 3.141592653589793 * 140.0 / sr));
        hfCoef   = (float) (1.0 - std::exp (-2.0 * 3.141592653589793 * 20000.0 / sr));
        snapParams();
        updateCoefficients();
    }

    void reset()
    {
        lowBoostShelf.reset(); lowAttenShelf.reset();
        highPeak.reset(); highAttenShelf.reset();
        txLf[0] = txLf[1] = 0;
        hfLp[0] = hfLp[1] = 0;
        sampleCounter = 0;
    }

    void setParams (const Params& p) { target = p; }

    void process (float& left, float& right)
    {
        // si.smoo on every continuous control
        auto smoo = [this] (float& state, float goal)
        { state = smooCoef * state + (1.0f - smooCoef) * goal; };
        smoo (sLowBoost, target.lowBoost);
        smoo (sLowAtten, target.lowAtten);
        smoo (sHighBoost, target.highBoost);
        smoo (sBandwidth, target.bandwidth);
        smoo (sHighAtten, target.highAtten);
        smoo (sDrive, target.drive);
        smoo (sOutput, target.output);

        if (++sampleCounter >= 16)
        {
            sampleCounter = 0;
            updateCoefficients();
        }

        left  = channel (left, 0);
        right = channel (right, 1);
    }

private:
    static float asymTanh (float k, float bias, float x)
    {
        float tb = std::tanh (k * bias);
        return (std::tanh (k * (x + bias)) - tb) / (k * (1.0f - tb * tb));
    }

    float channel (float x, int ch)
    {
        // passive network
        x = lowBoostShelf.process (x, ch);
        x = lowAttenShelf.process (x, ch);
        x = highPeak.process (x, ch);
        x = highAttenShelf.process (x, ch);

        // input transformer: LF saturates first
        txLf[ch] += lfCoef * (x - txLf[ch]);
        x = x + 0.35f * (std::tanh (2.2f * txLf[ch]) / 2.2f - txLf[ch]);

        // tube make-up: 12AX7 -> 12AU7 push-pull
        float k1 = 1.0f + sDrive * 0.28f;
        float k2 = 1.0f + sDrive * 0.18f;
        x = asymTanh (k1, 0.10f, x);
        x = asymTanh (k2, 0.04f, x);

        // output transformer HF softening
        hfLp[ch] += hfCoef * (x - hfLp[ch]);
        x = hfLp[ch];

        float outputDb = (sOutput - 5.0f) / 5.0f * 12.0f;
        return x * std::pow (10.0f, outputDb / 20.0f);
    }

    void snapParams()
    {
        sLowBoost = target.lowBoost;   sLowAtten = target.lowAtten;
        sHighBoost = target.highBoost; sBandwidth = target.bandwidth;
        sHighAtten = target.highAtten; sDrive = target.drive;
        sOutput = target.output;
    }

    void updateCoefficients()
    {
        static const double lowFreqs[4]  = { 20, 30, 60, 100 };
        static const double highFreqs[7] = { 3000, 4000, 5000, 8000, 10000, 12000, 16000 };
        static const double attenFreqs[3] = { 5000, 10000, 20000 };
        double lowFreq = lowFreqs[std::max (0, std::min (3, target.lowFreqSel))];
        double highFreq = highFreqs[std::max (0, std::min (6, target.highFreqSel))];
        double attenFreq = attenFreqs[std::max (0, std::min (2, target.highAttenSel))];

        double lowBoostDb  = sLowBoost / 10.0 * 13.5;
        double lowAttenDb  = -sLowAtten / 10.0 * 17.0;
        double highBoostDb = sHighBoost / 10.0 * 18.0;
        double highAttenDb = -sHighAtten / 10.0 * 16.0;
        double peakQ = 0.35 * std::pow (2.8 / 0.35, sBandwidth / 10.0);

        lowBoostShelf.setShelf (sr, lowFreq, lowBoostDb, false);
        lowAttenShelf.setShelf (sr, lowFreq * 1.5, lowAttenDb, false);
        highPeak.setPeak (sr, highFreq, peakQ, highBoostDb);
        highAttenShelf.setShelf (sr, attenFreq, highAttenDb, true);
    }

    double sr = 192000.0;
    Params target;
    float sLowBoost = 0, sLowAtten = 0, sHighBoost = 0, sBandwidth = 5;
    float sHighAtten = 0, sDrive = 3, sOutput = 5;
    float smooCoef = 0.999f, lfCoef = 0.01f, hfCoef = 0.5f;
    Biquad lowBoostShelf, lowAttenShelf, highPeak, highAttenShelf;
    float txLf[2] = {}, hfLp[2] = {};
    int sampleCounter = 0;
};

} // namespace pultec

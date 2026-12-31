declare name        "Innocenzi Pultec";
declare author      "Innocenzi";
declare description "Pultec EQP-1A style passive EQ with tube make-up stage, written in Faust";
declare version     "1.0";

import("stdfaust.lib");

// ---------------------------------------------------------------------------
// Innocenzi Pultec: passive-program EQ in the EQP-1A tradition.
// The famous trick is preserved: low BOOST and low ATTEN act at the same
// selected frequency (the attenuation shelf sits slightly higher), so using
// both together gives the classic Pultec low-end curve with a dip above it.
// After the passive network there is the tube make-up amplifier
// (asymmetric tanh stages, input/output transformer colour).
// The JUCE wrapper runs this whole chain at 4x oversampling and reports
// the latency to the host; IN bypass lives in the wrapper so latency
// stays constant.
// ---------------------------------------------------------------------------

// --- controls (0..10 like the hardware knobs, selectors stepped) ----------
lowFreqSel   = hslider("Low Freq[style:menu{'20 CPS':0;'30 CPS':1;'60 CPS':2;'100 CPS':3}]", 2, 0, 3, 1);
lowBoost     = hslider("Low Boost", 0, 0, 10, 0.01) : si.smoo;
lowAtten     = hslider("Low Atten", 0, 0, 10, 0.01) : si.smoo;

highFreqSel  = hslider("High Freq[style:menu{'3 KCS':0;'4 KCS':1;'5 KCS':2;'8 KCS':3;'10 KCS':4;'12 KCS':5;'16 KCS':6}]", 3, 0, 6, 1);
highBoost    = hslider("High Boost", 0, 0, 10, 0.01) : si.smoo;
bandwidth    = hslider("Bandwidth", 5, 0, 10, 0.01) : si.smoo;

highAttenSel = hslider("High Atten Freq[style:menu{'5 KCS':0;'10 KCS':1;'20 KCS':2}]", 1, 0, 2, 1);
highAtten    = hslider("High Atten", 0, 0, 10, 0.01) : si.smoo;

drive        = hslider("Drive", 3, 0, 10, 0.01) : si.smoo;
output       = hslider("Output", 5, 0, 10, 0.01) : si.smoo;

// --- selector frequencies (Hz) ---------------------------------------------
sel4(s, a, b, c, d) = select2(s == 0, select2(s == 1, select2(s == 2, d, c), b), a);
sel3(s, a, b, c)    = select2(s == 0, select2(s == 1, c, b), a);
sel7(s, a, b, c, d, e, f, g) =
    select2(s == 0, select2(s == 1, select2(s == 2, select2(s == 3,
        select2(s == 4, select2(s == 5, g, f), e), d), c), b), a);

lowFreq       = sel4(int(lowFreqSel), 20, 30, 60, 100);
highFreq      = sel7(int(highFreqSel), 3000, 4000, 5000, 8000, 10000, 12000, 16000);
highAttenFreq = sel3(int(highAttenSel), 5000, 10000, 20000);

// --- knob -> dB / Q mapping (hardware ranges) ------------------------------
lowBoostDb   = lowBoost  / 10 * 13.5;
lowAttenDb   = -lowAtten / 10 * 17.0;
highBoostDb  = highBoost / 10 * 18.0;
highAttenDb  = -highAtten / 10 * 16.0;
// bandwidth knob: 0 = broad, 10 = sharp
peakQ        = 0.35 * pow(2.8 / 0.35, bandwidth / 10);
outputDb     = (output - 5) / 5 * 12;

// --- tube make-up amplifier -------------------------------------------------
// Asymmetric tanh (bias -> even harmonics), two stages, transformer LF
// saturation on a low-passed split, gentle HF softening.
asymTanh(k, bias, x) = (ma.tanh(k * (x + bias)) - ma.tanh(k * bias))
                     / (k * (1 - ma.tanh(k * bias) * ma.tanh(k * bias)));

tubeStage(x) = x : asymTanh(k1, 0.10) : asymTanh(k2, 0.04)
with {
    k1 = 1.0 + drive * 0.28;   // 12AX7 input stage
    k2 = 1.0 + drive * 0.18;   // 12AU7 push-pull output stage
};

transformer(x) = x + 0.35 * (ma.tanh(2.2 * lf) / 2.2 - lf)
with {
    lf = x : fi.lowpass(1, 140);
};

makeup(x) = x : transformer : tubeStage : fi.lowpass(1, 20000);

// --- one channel: passive network -> make-up amp -> output ------------------
channel = fi.low_shelf(lowBoostDb, lowFreq)
        : fi.low_shelf(lowAttenDb, lowFreq * 1.5)
        : fi.peak_eq(highBoostDb, highFreq, peakQ)
        : fi.high_shelf(highAttenDb, highAttenFreq)
        : makeup
        : *(ba.db2linear(outputDb));

process = par(i, 2, channel);

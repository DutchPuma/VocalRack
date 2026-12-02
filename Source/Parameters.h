#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>

// Alle parameter-IDs op één plek, zodat processor en UI dezelfde namen gebruiken.
namespace ParamIDs
{
    // In / Out
    inline constexpr const char* inGain   = "inGain";
    inline constexpr const char* outGain  = "outGain";
    inline constexpr const char* autoGain = "autoGain"; // output even luid houden als de input (eerlijk vergelijken)
    inline constexpr const char* phaseInv = "phaseInv"; // polariteit omdraaien (Ø)

    // EQ: 7 banden, elk met On / Freq / Gain / Q  (IDs: eq1On, eq1Freq, ... eq7Q)
    inline constexpr const char* eqOn = "eqOn";
    inline constexpr int eqNumBands = 7;
    inline constexpr const char* sOn   = "On";
    inline constexpr const char* sFreq = "Freq";
    inline constexpr const char* sGain = "Gain";
    inline constexpr const char* sQ    = "Q";
    inline constexpr const char* sType = "Type";
    inline juce::String eqBand (int b, const char* suffix) { return "eq" + juce::String (b + 1) + suffix; }

    // De-esser
    inline constexpr const char* deOn     = "deOn";
    inline constexpr const char* deFreq   = "deFreq";
    inline constexpr const char* deThresh = "deThresh";
    inline constexpr const char* deRange  = "deRange";
    inline constexpr const char* deListen = "deListen";

    // Multiband compressor
    inline constexpr const char* mbOn    = "mbOn";
    inline constexpr const char* mbGain    = "mbGain";    // output gain van de multiband
    inline constexpr const char* mbLimiter = "mbLimiter"; // limiter na de multiband
    inline constexpr const char* mbMix     = "mbMix";     // parallelle compressie (dry/wet)

    // Noise gate (aan het begin van de keten)
    inline constexpr const char* gtOn      = "gtOn";
    inline constexpr const char* gtThresh  = "gtThresh";
    inline constexpr const char* gtRange   = "gtRange";
    inline constexpr const char* gtRelease = "gtRelease";

    // Doubler (na de saturatie)
    inline constexpr const char* dbOn     = "dbOn";
    inline constexpr const char* dbAmount = "dbAmount";
    inline constexpr const char* dbWidth  = "dbWidth";
    inline constexpr const char* dbDetune = "dbDetune";

    // Saturatie
    inline constexpr const char* satOn    = "satOn";
    inline constexpr const char* satType  = "satType";
    inline constexpr const char* satDrive = "satDrive";
    inline constexpr const char* satTone  = "satTone";
    inline constexpr const char* satMix   = "satMix";
    inline constexpr const char* satOut   = "satOut";

    // Per band: prefix "mbLow", "mbMid", "mbHigh" + suffix
    inline const juce::String bandPrefix[3] { "mbLow", "mbMid", "mbHigh" };
    inline juce::String band (int b, const char* suffix) { return bandPrefix[b] + suffix; }
    inline constexpr const char* sThresh  = "Thresh";
    inline constexpr const char* sRatio   = "Ratio";
    inline constexpr const char* sAttack  = "Attack";
    inline constexpr const char* sRelease = "Release";
    inline constexpr const char* sMakeup  = "Makeup";
    inline constexpr const char* sKnee    = "Knee";
    inline constexpr const char* sMode    = "Mode"; // A = actief, M = mute, B = bypass
    inline constexpr const char* sLo      = "Lo";   // begin van de band (Hz)
    inline constexpr const char* sHi      = "Hi";   // eind van de band (Hz)

    // Delay
    inline constexpr const char* dlOn       = "dlOn";
    inline constexpr const char* dlTime     = "dlTime";
    inline constexpr const char* dlSync     = "dlSync";
    inline constexpr const char* dlDivision = "dlDivision";
    inline constexpr const char* dlFeedback = "dlFeedback";
    inline constexpr const char* dlHighCut  = "dlHighCut";
    inline constexpr const char* dlPingPong = "dlPingPong";
    inline constexpr const char* dlLevel    = "dlLevel";
    inline constexpr const char* dlDuck     = "dlDuck";

    // Reverb
    inline constexpr const char* rvOn       = "rvOn";
    inline constexpr const char* rvPreDelay = "rvPreDelay";
    inline constexpr const char* rvSize     = "rvSize";
    inline constexpr const char* rvDamping  = "rvDamping";
    inline constexpr const char* rvWidth    = "rvWidth";
    inline constexpr const char* rvLowCut   = "rvLowCut";
    inline constexpr const char* rvLevel    = "rvLevel";
    inline constexpr const char* rvDuck     = "rvDuck";
}

// EQ-banden: namen en standaardinstelling (vocal-vriendelijk startpunt)
inline const juce::StringArray eqBandNames { "Low Cut", "Low Shelf", "Bell 1", "Bell 2", "Bell 3", "High Shelf", "High Cut" };
inline constexpr bool  eqDefaultOn[]   { true,   false,  true,   false,  true,   true,    false };
inline constexpr float eqDefaultFreq[] { 90.0f,  150.0f, 300.0f, 1000.0f, 3500.0f, 12000.0f, 18000.0f };
inline constexpr float eqDefaultGain[] { 0.0f,   0.0f,   -2.0f,  0.0f,   2.0f,   2.0f,    0.0f };
inline constexpr float eqDefaultQ[]    { 0.707f, 0.707f, 1.2f,   1.0f,   1.0f,   0.707f,  0.707f };
inline constexpr float eqMaxGainDb = 18.0f;

// Filtertypes (zelfde volgorde als VocalEQ::BandType). Het getal bij de cuts is de helling in dB per octaaf.
// De steile varianten staan achteraan, zodat oude projecten en presets hun type houden.
inline const juce::StringArray eqTypeNames { "Low Cut 12", "Low Shelf", "Bell", "Notch", "Band Pass", "High Shelf", "High Cut 12",
                                             "Low Cut 24", "Low Cut 48", "High Cut 24", "High Cut 48" };
inline constexpr int eqDefaultType[] { 0, 1, 2, 2, 2, 5, 6 };

// Delay-noten (tempo-sync). Waarde = lengte in kwartnoten (beats).
inline const juce::StringArray delayDivisionNames { "1/16", "1/8 triplet", "1/8", "1/8 dotted", "1/4", "1/4 dotted", "1/2" };
inline constexpr double delayDivisionBeats[] { 0.25, 1.0 / 3.0, 0.5, 0.75, 1.0, 1.5, 2.0 };

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    // ---------- Hoe waardes als tekst worden getoond ----------
    auto hzToText = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (roundToInt (v)) + " Hz"; };
    auto hzFromText = [] (const String& t) { auto v = t.getFloatValue(); return t.containsIgnoreCase ("k") ? v * 1000.0f : v; };
    auto dbToText = [] (float v, int) { return String (v, 1) + " dB"; };
    auto msToText = [] (float v, int) { return v < 10.0f ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms"; };
    auto pctToText = [] (float v, int) { return String (roundToInt (v)) + " %"; };
    auto ratioToText = [] (float v, int) { return String (v, 1) + ":1"; };
    auto qToText = [] (float v, int) { return "Q " + String (v, 2); };
    auto numFromText = [] (const String& t) { return t.getFloatValue(); };

    auto skewed = [] (float lo, float hi, float centre)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    };

    auto addFloat = [&] (const String& id, const String& name, NormalisableRange<float> range, float def,
                         std::function<String (float, int)> toText,
                         std::function<float (const String&)> fromText)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
                                                           AudioParameterFloatAttributes()
                                                               .withStringFromValueFunction (toText)
                                                               .withValueFromStringFunction (fromText)));
    };

    auto addHz  = [&] (const String& id, const String& name, float lo, float hi, float def) { addFloat (id, name, skewed (lo, hi, std::sqrt (lo * hi)), def, hzToText, hzFromText); };
    auto addDb  = [&] (const String& id, const String& name, float lo, float hi, float def) { addFloat (id, name, { lo, hi, 0.1f }, def, dbToText, numFromText); };
    auto addMs  = [&] (const String& id, const String& name, float lo, float hi, float def, float centre) { addFloat (id, name, skewed (lo, hi, centre), def, msToText, numFromText); };
    auto addPct = [&] (const String& id, const String& name, float lo, float hi, float def) { addFloat (id, name, { lo, hi, 1.0f }, def, pctToText, numFromText); };
    auto addQ   = [&] (const String& id, const String& name, float def) { addFloat (id, name, skewed (0.1f, 10.0f, 1.0f), def, qToText, numFromText); };
    auto addBool = [&] (const String& id, const String& name, bool def) { layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };

    // ---------- In / Out ----------
    addDb (ParamIDs::inGain,  "Input",  -24.0f, 24.0f, 0.0f);
    addDb (ParamIDs::outGain, "Output", -24.0f, 24.0f, 0.0f);
    addBool (ParamIDs::autoGain, "Auto Gain", false);
    addBool (ParamIDs::phaseInv, "Phase Invert", false);

    // ---------- Noise gate ----------
    addBool (ParamIDs::gtOn, "Gate On", false);
    addDb (ParamIDs::gtThresh, "Gate Threshold", -80.0f, 0.0f, -50.0f);
    addDb (ParamIDs::gtRange,  "Gate Range",     0.0f, 60.0f, 20.0f);
    addMs (ParamIDs::gtRelease, "Gate Release",  10.0f, 1000.0f, 150.0f, 150.0f);

    // ---------- EQ ----------
    addBool (ParamIDs::eqOn, "EQ On", true);
    for (int b = 0; b < ParamIDs::eqNumBands; ++b)
    {
        const auto name = eqBandNames[b];
        addBool (ParamIDs::eqBand (b, ParamIDs::sOn), name + " On", eqDefaultOn[b]);
        addHz (ParamIDs::eqBand (b, ParamIDs::sFreq), name + " Freq", 20.0f, 20000.0f, eqDefaultFreq[b]);
        addDb (ParamIDs::eqBand (b, ParamIDs::sGain), name + " Gain", -eqMaxGainDb, eqMaxGainDb, eqDefaultGain[b]);
        addQ  (ParamIDs::eqBand (b, ParamIDs::sQ),    name + " Q",    eqDefaultQ[b]);
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::eqBand (b, ParamIDs::sType), 1 },
                                                            name + " Type", eqTypeNames, eqDefaultType[b]));
    }

    // ---------- De-esser ----------
    addBool (ParamIDs::deOn, "De-Ess On", true);
    addHz (ParamIDs::deFreq,   "Freq",      3000.0f, 12000.0f, 6500.0f);
    addDb (ParamIDs::deThresh, "Threshold", -60.0f,  0.0f,     -30.0f);
    addDb (ParamIDs::deRange,  "Range",     0.0f,    24.0f,    8.0f);
    addBool (ParamIDs::deListen, "Listen", false);

    // ---------- Multiband compressor ----------
    addBool (ParamIDs::mbOn, "Multiband On", true);
    addDb (ParamIDs::mbGain,  "MB Gain",     -24.0f,  24.0f,    0.0f);
    addBool (ParamIDs::mbLimiter, "Limiter", false);
    addPct (ParamIDs::mbMix, "MB Mix", 0.0f, 100.0f, 100.0f);

    const char* bandNames[3]     { "Low", "Mid", "High" };
    const float defThresh[3]     { -24.0f, -20.0f, -22.0f };
    const float defRatio[3]      { 3.0f, 3.0f, 2.5f };
    const float defAttack[3]     { 20.0f, 10.0f, 5.0f };
    const float defRelease[3]    { 150.0f, 120.0f, 100.0f };
    const float defLo[3]         { 20.0f, 250.0f, 3000.0f };    // banden mogen vrij overlappen of gaten hebben
    const float defHi[3]         { 250.0f, 3000.0f, 20000.0f };

    for (int b = 0; b < 3; ++b)
    {
        const String n (bandNames[b]);
        addDb (ParamIDs::band (b, ParamIDs::sThresh), n + " Thresh", -60.0f, 0.0f, defThresh[b]);
        addFloat (ParamIDs::band (b, ParamIDs::sRatio), n + " Ratio", skewed (1.0f, 20.0f, 4.0f), defRatio[b], ratioToText, numFromText);
        addMs (ParamIDs::band (b, ParamIDs::sAttack),  n + " Attack",  0.1f, 200.0f,  defAttack[b], 15.0f);
        addMs (ParamIDs::band (b, ParamIDs::sRelease), n + " Release", 10.0f, 1000.0f, defRelease[b], 150.0f);
        addDb (ParamIDs::band (b, ParamIDs::sMakeup),  n + " Makeup",  -12.0f, 24.0f, 0.0f);
        addDb (ParamIDs::band (b, ParamIDs::sKnee),    n + " Knee",    0.0f, 24.0f, 6.0f);
        addHz (ParamIDs::band (b, ParamIDs::sLo), n + " From", 20.0f, 20000.0f, defLo[b]);
        addHz (ParamIDs::band (b, ParamIDs::sHi), n + " To",   20.0f, 20000.0f, defHi[b]);
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::band (b, ParamIDs::sMode), 1 },
                                                            n + " Mode", StringArray { "Active", "Mute", "Bypass" }, 0));
    }

    // ---------- Delay ----------
    addBool (ParamIDs::dlOn, "Delay On", true);
    addMs (ParamIDs::dlTime, "Time", 1.0f, 2000.0f, 250.0f, 300.0f);
    addBool (ParamIDs::dlSync, "Sync", true);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::dlDivision, 1 }, "Note", delayDivisionNames, 4));
    addPct (ParamIDs::dlFeedback, "Feedback", 0.0f, 95.0f, 30.0f);
    addHz (ParamIDs::dlHighCut, "High Cut", 1000.0f, 20000.0f, 6000.0f);
    addBool (ParamIDs::dlPingPong, "Ping-Pong", true);
    addPct (ParamIDs::dlLevel, "Level", 0.0f, 100.0f, 15.0f);
    addPct (ParamIDs::dlDuck,  "Duck",  0.0f, 100.0f, 40.0f);

    // ---------- Reverb ----------
    addBool (ParamIDs::rvOn, "Reverb On", true);
    addMs (ParamIDs::rvPreDelay, "Pre-Delay", 0.0f, 200.0f, 20.0f, 40.0f);
    addPct (ParamIDs::rvSize,    "Size",    0.0f, 100.0f, 55.0f);
    addPct (ParamIDs::rvDamping, "Damping", 0.0f, 100.0f, 50.0f);
    addPct (ParamIDs::rvWidth,   "Width",   0.0f, 100.0f, 100.0f);
    addHz (ParamIDs::rvLowCut, "Low Cut", 20.0f, 1000.0f, 250.0f);
    addPct (ParamIDs::rvLevel,   "Level",   0.0f, 100.0f, 15.0f);
    addPct (ParamIDs::rvDuck,    "Duck",    0.0f, 100.0f, 30.0f);

    // ---------- Saturatie ----------
    addBool (ParamIDs::satOn, "Saturation On", false);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::satType, 1 }, "Sat Type", StringArray { "Tape", "Tube" }, 0));
    addFloat (ParamIDs::satDrive, "Drive", { 0.0f, 24.0f, 0.1f }, 6.0f, dbToText, numFromText);
    addHz (ParamIDs::satTone, "Tone", 1000.0f, 20000.0f, 12000.0f);
    addPct (ParamIDs::satMix, "Sat Mix", 0.0f, 100.0f, 100.0f);
    addDb (ParamIDs::satOut, "Sat Out", -12.0f, 12.0f, 0.0f);

    // ---------- Doubler ----------
    addBool (ParamIDs::dbOn, "Doubler On", false);
    addPct (ParamIDs::dbAmount, "Amount", 0.0f, 100.0f, 35.0f);
    addPct (ParamIDs::dbWidth,  "Width",  0.0f, 100.0f, 100.0f);
    addPct (ParamIDs::dbDetune, "Detune", 0.0f, 100.0f, 40.0f);

    return layout;
}

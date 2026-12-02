#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

#include "Parameters.h"

// Fabriekspresets: startpunten voor verschillende soorten vocals.
// Een preset zet eerst alles op standaard en past dan alleen de genoemde waardes aan.
namespace Presets
{
    struct Value
    {
        juce::String id;
        float value; // in echte eenheden (Hz, dB, %, 0/1 voor aan/uit, index voor keuzes)
    };

    struct Preset
    {
        juce::String name;
        std::vector<Value> values;
    };

    inline const std::vector<Preset>& factory()
    {
        using namespace ParamIDs;

        // Delay-noten: 0=1/16  1=1/8T  2=1/8  3=1/8 dotted  4=1/4  5=1/4 dotted  6=1/2
        static const std::vector<Preset> presets
        {
            { "Init", {} },

            { "Rap Lead", {
                { eqBand (0, sFreq), 100.0f },
                { eqBand (2, sFreq), 300.0f }, { eqBand (2, sGain), -3.0f }, { eqBand (2, sQ), 1.2f },
                { eqBand (4, sFreq), 4000.0f }, { eqBand (4, sGain), 3.0f },
                { eqBand (5, sFreq), 10000.0f }, { eqBand (5, sGain), 3.0f },
                { deThresh, -28.0f }, { deRange, 8.0f },
                { band (0, sLo), 120.0f },
                { band (0, sThresh), -26.0f }, { band (0, sRatio), 4.0f },
                { band (1, sThresh), -22.0f }, { band (1, sRatio), 4.0f },
                { band (2, sThresh), -24.0f }, { band (2, sRatio), 3.0f },
                { satOn, 1.0f }, { satType, 0.0f }, { satDrive, 6.0f }, { satMix, 60.0f },
                { dlDivision, 4.0f }, { dlLevel, 12.0f }, { dlFeedback, 25.0f }, { dlDuck, 60.0f },
                { rvSize, 35.0f }, { rvLevel, 10.0f }, { rvPreDelay, 30.0f }, { rvDuck, 50.0f },
            } },

            { "R&B Lead", {
                { eqBand (2, sFreq), 250.0f }, { eqBand (2, sGain), -2.0f },
                { eqBand (4, sFreq), 3000.0f }, { eqBand (4, sGain), 2.0f },
                { eqBand (5, sGain), 4.0f },
                { deThresh, -30.0f },
                { band (0, sRatio), 3.0f }, { band (1, sRatio), 3.0f }, { band (2, sRatio), 2.5f },
                { mbMix, 80.0f },
                { satOn, 1.0f }, { satType, 1.0f }, { satDrive, 4.0f }, { satMix, 40.0f },
                { dlDivision, 3.0f }, { dlLevel, 18.0f }, { dlFeedback, 35.0f }, { dlDuck, 50.0f },
                { rvSize, 70.0f }, { rvLevel, 22.0f }, { rvPreDelay, 40.0f }, { rvDamping, 40.0f }, { rvDuck, 40.0f },
            } },

            { "Podcast / Spraak", {
                { eqBand (0, sFreq), 80.0f },
                { eqBand (1, sOn), 1.0f }, { eqBand (1, sFreq), 150.0f }, { eqBand (1, sGain), 2.0f },
                { eqBand (2, sFreq), 400.0f }, { eqBand (2, sGain), -3.0f },
                { eqBand (4, sFreq), 3000.0f }, { eqBand (4, sGain), 2.0f },
                { eqBand (5, sGain), 0.0f },
                { deThresh, -32.0f },
                { band (0, sThresh), -30.0f }, { band (1, sThresh), -30.0f }, { band (2, sThresh), -30.0f },
                { band (0, sKnee), 10.0f }, { band (1, sKnee), 10.0f }, { band (2, sKnee), 10.0f },
                { mbLimiter, 1.0f },
                { dlOn, 0.0f }, { rvOn, 0.0f },
            } },

            { "Backing Vocals", {
                { eqBand (0, sFreq), 200.0f },
                { eqBand (2, sFreq), 300.0f }, { eqBand (2, sGain), -4.0f },
                { eqBand (5, sFreq), 10000.0f }, { eqBand (5, sGain), 2.0f },
                { eqBand (6, sOn), 1.0f }, { eqBand (6, sFreq), 12000.0f },
                { deThresh, -34.0f }, { deRange, 10.0f },
                { band (0, sThresh), -26.0f }, { band (1, sThresh), -26.0f }, { band (2, sThresh), -26.0f },
                { band (0, sRatio), 4.0f }, { band (1, sRatio), 4.0f }, { band (2, sRatio), 4.0f },
                { dlLevel, 15.0f }, { dlFeedback, 30.0f }, { dlDuck, 30.0f },
                { rvSize, 75.0f }, { rvLevel, 30.0f }, { rvDuck, 20.0f },
            } },

            { "Lo-Fi Telefoon", {
                { eqBand (0, sFreq), 400.0f }, { eqBand (0, sQ), 1.0f },
                { eqBand (3, sOn), 1.0f }, { eqBand (3, sFreq), 1500.0f }, { eqBand (3, sGain), 6.0f }, { eqBand (3, sQ), 1.0f },
                { eqBand (5, sGain), 0.0f },
                { eqBand (6, sOn), 1.0f }, { eqBand (6, sFreq), 3500.0f }, { eqBand (6, sQ), 1.0f },
                { band (0, sRatio), 6.0f }, { band (1, sRatio), 6.0f }, { band (2, sRatio), 6.0f },
                { satOn, 1.0f }, { satType, 1.0f }, { satDrive, 18.0f }, { satTone, 5000.0f },
                { dlOn, 0.0f },
                { rvSize, 20.0f }, { rvLevel, 8.0f },
            } },

            { "Melodic Trap", {
                { gtOn, 1.0f }, { gtThresh, -48.0f }, { gtRange, 15.0f },
                { eqBand (0, sFreq), 110.0f },
                { eqBand (2, sFreq), 350.0f }, { eqBand (2, sGain), -3.0f },
                { eqBand (4, sFreq), 5000.0f }, { eqBand (4, sGain), 3.0f },
                { eqBand (5, sFreq), 12000.0f }, { eqBand (5, sGain), 4.0f },
                { deThresh, -30.0f }, { deRange, 10.0f },
                { band (0, sLo), 120.0f },
                { band (1, sThresh), -24.0f }, { band (1, sRatio), 4.0f },
                { satOn, 1.0f }, { satType, 0.0f }, { satDrive, 8.0f }, { satMix, 50.0f },
                { dbOn, 1.0f }, { dbAmount, 25.0f }, { dbDetune, 35.0f },
                { dlDivision, 3.0f }, { dlLevel, 18.0f }, { dlFeedback, 35.0f }, { dlDuck, 70.0f },
                { rvSize, 65.0f }, { rvLevel, 18.0f }, { rvPreDelay, 35.0f }, { rvDuck, 60.0f },
            } },

            { "Airy Pop", {
                { eqBand (0, sFreq), 100.0f },
                { eqBand (2, sFreq), 280.0f }, { eqBand (2, sGain), -2.5f },
                { eqBand (4, sFreq), 3200.0f }, { eqBand (4, sGain), 1.5f },
                { eqBand (5, sFreq), 14000.0f }, { eqBand (5, sGain), 5.0f },
                { deThresh, -32.0f }, { deRange, 10.0f },
                { mbMix, 70.0f },
                { satOn, 1.0f }, { satType, 1.0f }, { satDrive, 3.0f }, { satMix, 35.0f },
                { dbOn, 1.0f }, { dbAmount, 20.0f }, { dbDetune, 25.0f },
                { dlDivision, 5.0f }, { dlLevel, 12.0f }, { dlFeedback, 30.0f }, { dlDuck, 60.0f },
                { rvSize, 80.0f }, { rvLevel, 22.0f }, { rvPreDelay, 45.0f }, { rvDamping, 35.0f }, { rvDuck, 45.0f },
            } },

            { "Opname schoonmaken", {
                { gtOn, 1.0f }, { gtThresh, -45.0f }, { gtRange, 25.0f }, { gtRelease, 200.0f },
                { eqBand (0, sFreq), 90.0f },
                { mbOn, 0.0f }, { dlOn, 0.0f }, { rvOn, 0.0f },
            } },
        };

        return presets;
    }

    // Fabriekspresets per module (sleutel = voorvoegsel van de parameter-ID's).
    // Alleen de genoemde waardes wijken af van de standaard van die module.
    inline const std::vector<Preset>& moduleFactory (const juce::String& prefix)
    {
        using namespace ParamIDs;

        // ---------- EQ ----------
        // Banden: 0 Low Cut, 1 Low Shelf, 2-4 Bell, 5 High Shelf, 6 High Cut
        static const std::vector<Preset> eqPresets
        {
            { "Vocal Clean", {} },
            { "Warm", {
                { eqBand (0, sFreq), 70.0f },
                { eqBand (1, sOn), 1.0f }, { eqBand (1, sFreq), 180.0f }, { eqBand (1, sGain), 2.5f },
                { eqBand (2, sFreq), 350.0f }, { eqBand (2, sGain), -1.0f },
                { eqBand (4, sFreq), 4000.0f }, { eqBand (4, sGain), -1.5f },
                { eqBand (5, sFreq), 10000.0f }, { eqBand (5, sGain), -1.0f },
            } },
            { "Bright & Air", {
                { eqBand (0, sFreq), 110.0f },
                { eqBand (2, sFreq), 300.0f }, { eqBand (2, sGain), -2.5f },
                { eqBand (4, sFreq), 5000.0f }, { eqBand (4, sGain), 3.0f }, { eqBand (4, sQ), 0.8f },
                { eqBand (5, sFreq), 12000.0f }, { eqBand (5, sGain), 5.0f },
            } },
            { "De-Mud", {
                { eqBand (0, sFreq), 120.0f },
                { eqBand (2, sFreq), 280.0f }, { eqBand (2, sGain), -4.0f }, { eqBand (2, sQ), 1.0f },
                { eqBand (3, sOn), 1.0f }, { eqBand (3, sFreq), 550.0f }, { eqBand (3, sGain), -2.5f }, { eqBand (3, sQ), 1.4f },
                { eqBand (4, sFreq), 3500.0f }, { eqBand (4, sGain), 1.5f },
            } },
            { "Radio", {
                { eqBand (0, sFreq), 180.0f }, { eqBand (0, sQ), 1.0f },
                { eqBand (2, sFreq), 400.0f }, { eqBand (2, sGain), -3.0f },
                { eqBand (3, sOn), 1.0f }, { eqBand (3, sFreq), 2500.0f }, { eqBand (3, sGain), 4.0f }, { eqBand (3, sQ), 0.9f },
                { eqBand (5, sGain), 0.0f },
                { eqBand (6, sOn), 1.0f }, { eqBand (6, sFreq), 9000.0f },
            } },
            { "Telefoon", {
                { eqBand (0, sFreq), 400.0f }, { eqBand (0, sQ), 1.0f },
                { eqBand (3, sOn), 1.0f }, { eqBand (3, sFreq), 1500.0f }, { eqBand (3, sGain), 6.0f }, { eqBand (3, sQ), 1.0f },
                { eqBand (5, sGain), 0.0f },
                { eqBand (6, sOn), 1.0f }, { eqBand (6, sFreq), 3500.0f }, { eqBand (6, sQ), 1.0f },
            } },
        };

        // ---------- De-Esser ----------
        static const std::vector<Preset> dePresets
        {
            { "Normaal", {} },
            { "Zacht", { { deThresh, -24.0f }, { deRange, 5.0f } } },
            { "Stevig", { { deThresh, -36.0f }, { deRange, 12.0f } } },
            { "Vrouwenstem", { { deFreq, 7500.0f }, { deThresh, -30.0f }, { deRange, 8.0f } } },
            { "Mannenstem", { { deFreq, 5500.0f }, { deThresh, -30.0f }, { deRange, 8.0f } } },
        };

        // ---------- Multiband ----------
        static const std::vector<Preset> mbPresets
        {
            { "Gentle Glue", {
                { band (0, sThresh), -20.0f }, { band (1, sThresh), -18.0f }, { band (2, sThresh), -20.0f },
                { band (0, sRatio), 2.0f }, { band (1, sRatio), 2.0f }, { band (2, sRatio), 2.0f },
                { band (0, sKnee), 12.0f }, { band (1, sKnee), 12.0f }, { band (2, sKnee), 12.0f },
            } },
            { "Rap Upfront", {
                { band (0, sLo), 120.0f },
                { band (0, sThresh), -26.0f }, { band (0, sRatio), 4.0f },
                { band (1, sThresh), -22.0f }, { band (1, sRatio), 4.0f }, { band (1, sAttack), 5.0f },
                { band (2, sThresh), -24.0f }, { band (2, sRatio), 3.0f },
                { band (1, sMakeup), 2.0f },
            } },
            { "Tame Harsh", {
                { band (0, sMode), 2.0f }, { band (1, sMode), 2.0f },     // alleen de hoge band werkt
                { band (2, sLo), 2500.0f }, { band (2, sHi), 8000.0f },
                { band (2, sThresh), -30.0f }, { band (2, sRatio), 5.0f }, { band (2, sAttack), 2.0f }, { band (2, sRelease), 80.0f },
            } },
            { "De-Box", {
                { band (0, sMode), 2.0f }, { band (2, sMode), 2.0f },     // alleen de middenband werkt
                { band (1, sLo), 300.0f }, { band (1, sHi), 800.0f },
                { band (1, sThresh), -28.0f }, { band (1, sRatio), 4.0f },
            } },
            { "Bass Control", {
                { band (1, sMode), 2.0f }, { band (2, sMode), 2.0f },     // alleen de lage band werkt
                { band (0, sLo), 20.0f }, { band (0, sHi), 220.0f },
                { band (0, sThresh), -30.0f }, { band (0, sRatio), 6.0f }, { band (0, sAttack), 10.0f },
            } },
            { "Parallel Smash", {
                { band (0, sThresh), -36.0f }, { band (1, sThresh), -36.0f }, { band (2, sThresh), -36.0f },
                { band (0, sRatio), 10.0f }, { band (1, sRatio), 10.0f }, { band (2, sRatio), 10.0f },
                { band (0, sMakeup), 8.0f }, { band (1, sMakeup), 8.0f }, { band (2, sMakeup), 8.0f },
                { mbMix, 35.0f },
            } },
        };

        // ---------- Saturation ----------
        static const std::vector<Preset> satPresets
        {
            { "Subtle Tape", { { satOn, 1.0f }, { satType, 0.0f }, { satDrive, 4.0f }, { satMix, 60.0f } } },
            { "Warm Tube",   { { satOn, 1.0f }, { satType, 1.0f }, { satDrive, 8.0f }, { satTone, 10000.0f }, { satMix, 70.0f } } },
            { "Gritty",      { { satOn, 1.0f }, { satType, 1.0f }, { satDrive, 18.0f }, { satTone, 7000.0f }, { satMix, 100.0f }, { satOut, -2.0f } } },
        };

        // ---------- Delay ----------
        // Noten: 0=1/16  1=1/8T  2=1/8  3=1/8 dotted  4=1/4  5=1/4 dotted  6=1/2
        static const std::vector<Preset> dlPresets
        {
            { "Slapback", {
                { dlSync, 0.0f }, { dlTime, 110.0f }, { dlFeedback, 0.0f }, { dlPingPong, 0.0f },
                { dlLevel, 20.0f }, { dlHighCut, 5000.0f }, { dlDuck, 20.0f },
            } },
            { "1/4 Echo", { { dlDivision, 4.0f }, { dlFeedback, 30.0f }, { dlLevel, 15.0f }, { dlPingPong, 0.0f } } },
            { "1/8 Dotted Ping-Pong", { { dlDivision, 3.0f }, { dlFeedback, 35.0f }, { dlLevel, 18.0f }, { dlPingPong, 1.0f } } },
            { "Long Throw", {
                { dlDivision, 6.0f }, { dlFeedback, 50.0f }, { dlLevel, 25.0f }, { dlHighCut, 4000.0f }, { dlDuck, 75.0f },
            } },
            { "Subtle Space", { { dlDivision, 2.0f }, { dlFeedback, 15.0f }, { dlLevel, 8.0f }, { dlHighCut, 4500.0f } } },
        };

        // ---------- Reverb ----------
        static const std::vector<Preset> rvPresets
        {
            { "Small Room",    { { rvSize, 25.0f }, { rvDamping, 60.0f }, { rvPreDelay, 10.0f }, { rvLevel, 12.0f } } },
            { "Vocal Plate",   { { rvSize, 55.0f }, { rvDamping, 30.0f }, { rvPreDelay, 25.0f }, { rvLowCut, 300.0f }, { rvLevel, 18.0f } } },
            { "Large Hall",    { { rvSize, 85.0f }, { rvDamping, 45.0f }, { rvPreDelay, 40.0f }, { rvLevel, 22.0f }, { rvDuck, 45.0f } } },
            { "Dark Ambience", { { rvSize, 70.0f }, { rvDamping, 85.0f }, { rvLowCut, 200.0f }, { rvLevel, 20.0f } } },
            { "Wide Vocal",    { { rvSize, 60.0f }, { rvWidth, 100.0f }, { rvPreDelay, 30.0f }, { rvLevel, 16.0f }, { rvDuck, 35.0f } } },
        };

        // ---------- Gate ----------
        static const std::vector<Preset> gtPresets
        {
            { "Licht (ademhaling)", { { gtOn, 1.0f }, { gtThresh, -55.0f }, { gtRange, 12.0f }, { gtRelease, 250.0f } } },
            { "Thuisstudio",        { { gtOn, 1.0f }, { gtThresh, -48.0f }, { gtRange, 20.0f }, { gtRelease, 180.0f } } },
            { "Strak",              { { gtOn, 1.0f }, { gtThresh, -40.0f }, { gtRange, 40.0f }, { gtRelease, 100.0f } } },
        };

        // ---------- Doubler ----------
        static const std::vector<Preset> dbPresets
        {
            { "Subtiel",   { { dbOn, 1.0f }, { dbAmount, 20.0f }, { dbWidth, 70.0f },  { dbDetune, 25.0f } } },
            { "Breed",     { { dbOn, 1.0f }, { dbAmount, 35.0f }, { dbWidth, 100.0f }, { dbDetune, 40.0f } } },
            { "Koor-achtig", { { dbOn, 1.0f }, { dbAmount, 55.0f }, { dbWidth, 100.0f }, { dbDetune, 75.0f } } },
        };

        static const std::vector<Preset> none;

        if (prefix == "eq")  return eqPresets;
        if (prefix == "de")  return dePresets;
        if (prefix == "mb")  return mbPresets;
        if (prefix == "sat") return satPresets;
        if (prefix == "dl")  return dlPresets;
        if (prefix == "rv")  return rvPresets;
        if (prefix == "gt")  return gtPresets;
        if (prefix == "db")  return dbPresets;
        return none;
    }

    inline juce::StringArray names()
    {
        juce::StringArray result;
        for (auto& p : factory())
            result.add (p.name);
        return result;
    }

    // Moet op de message thread worden aangeroepen (vanuit de UI)
    inline void apply (juce::AudioProcessorValueTreeState& apvts, int index)
    {
        const auto& all = factory();
        if (index < 0 || index >= (int) all.size())
            return;

        auto set = [] (juce::RangedAudioParameter* p, float normalised)
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (normalised);
            p->endChangeGesture();
        };

        // 1) Alles terug naar standaard
        for (auto* param : apvts.processor.getParameters())
            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (param))
                set (p, p->getDefaultValue());

        // 2) Waardes van de preset
        for (auto& v : all[(size_t) index].values)
            if (auto* p = apvts.getParameter (v.id))
                set (p, p->convertTo0to1 (v.value));
    }
}

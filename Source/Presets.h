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

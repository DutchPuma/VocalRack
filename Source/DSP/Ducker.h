#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

// Ducking: luistert naar de droge stem en geeft een gain (0..1) voor het natte signaal.
// Zing je, dan gaan echo/galm omlaag; in de pauzes komen ze terug.
//   amount 0   = geen ducking
//   amount 1   = bij luid zingen bijna helemaal weg
class Ducker
{
public:
    void prepare (double sampleRate)
    {
        attackCoeff  = std::exp (-1.0f / (0.005f * (float) sampleRate)); // 5 ms
        releaseCoeff = std::exp (-1.0f / (0.300f * (float) sampleRate)); // 300 ms: rustig terugkomen
        reset();
    }

    void reset() { envelope = 0.0f; }

    void setAmount (float amount01) { amount = juce::jlimit (0.0f, 1.0f, amount01); }

    // Eén keer per sample aanroepen met het luidste droge kanaal (absolute waarde)
    float process (float dryPeak)
    {
        const float coeff = dryPeak > envelope ? attackCoeff : releaseCoeff;
        envelope = dryPeak + coeff * (envelope - dryPeak);

        if (amount <= 0.0f)
            return 1.0f;

        // -45 dB = niets, -15 dB en harder = volledige ducking
        const float db = juce::Decibels::gainToDecibels (envelope, -100.0f);
        const float t = juce::jlimit (0.0f, 1.0f, (db + 45.0f) / 30.0f);
        return 1.0f - amount * 0.9f * t;
    }

private:
    float envelope = 0.0f, attackCoeff = 0.0f, releaseCoeff = 0.0f, amount = 0.0f;
};

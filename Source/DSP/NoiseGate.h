#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>

// Noise gate / expander voor de stem: haalt ademhaling, koptelefoon-lek en ruis
// tussen de zinnen weg. Onder de threshold gaat het geluid 'range' dB omlaag.
// - Hysterese (opent op threshold, sluit 4 dB lager) tegen klapperen
// - Hold van 40 ms zodat woordeinden niet worden afgekapt
// - Zachte overgang (1 ms open, 'release' ms dicht)
class NoiseGate
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        detectorCoeff = std::exp (-1.0f / (0.002f * (float) sampleRate)); // 2 ms detector
        openCoeff     = std::exp (-1.0f / (0.001f * (float) sampleRate)); // 1 ms open
        holdSamples   = (int) (0.040 * sampleRate);
        setParameters (thresholdDb, rangeDb, releaseMs);
        reset();
    }

    void reset()
    {
        envelope = 0.0f;
        gain = 1.0f;
        holdCounter = 0;
        open = true;
        reductionDb.store (0.0f);
    }

    void setParameters (float newThresholdDb, float newRangeDb, float newReleaseMs)
    {
        thresholdDb = newThresholdDb;
        rangeDb = juce::jlimit (0.0f, 80.0f, newRangeDb);
        releaseMs = juce::jmax (5.0f, newReleaseMs);
        closeCoeff = std::exp (-1.0f / (releaseMs * 0.001f * (float) sampleRate));
        openThreshold = juce::Decibels::decibelsToGain (thresholdDb);
        closeThreshold = juce::Decibels::decibelsToGain (thresholdDb - 4.0f);
        floorGain = juce::Decibels::decibelsToGain (-rangeDb);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();
        float minGain = 1.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                peak = juce::jmax (peak, std::abs (buffer.getSample (ch, i)));

            // Snelle detector: direct omhoog, 2 ms omlaag
            envelope = peak > envelope ? peak : peak + detectorCoeff * (envelope - peak);

            if (envelope >= openThreshold)
            {
                open = true;
                holdCounter = holdSamples;
            }
            else if (envelope < closeThreshold)
            {
                if (holdCounter > 0)
                    --holdCounter;
                else
                    open = false;
            }

            const float target = open ? 1.0f : floorGain;
            const float coeff = target > gain ? openCoeff : closeCoeff;
            gain = target + coeff * (gain - target);

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample (ch, i, buffer.getSample (ch, i) * gain);

            minGain = juce::jmin (minGain, gain);
        }

        if (envelope < 1.0e-15f) envelope = 0.0f;
        reductionDb.store (-juce::Decibels::gainToDecibels (minGain, -80.0f));
    }

    float getReductionDb() const { return reductionDb.load(); }
    void clearMeter() { reductionDb.store (0.0f); }

private:
    double sampleRate = 44100.0;
    float thresholdDb = -50.0f, rangeDb = 20.0f, releaseMs = 150.0f;
    float openThreshold = 0.003f, closeThreshold = 0.002f, floorGain = 0.1f;
    float detectorCoeff = 0.99f, openCoeff = 0.9f, closeCoeff = 0.999f;
    float envelope = 0.0f, gain = 1.0f;
    int holdSamples = 1764, holdCounter = 0;
    bool open = true;
    std::atomic<float> reductionDb { 0.0f };
};

#pragma once

#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <cmath>

// Split-band de-esser: alleen het hoge deel (boven 'freq') wordt zachter gemaakt
// als de sisklanken (s, sh, t) boven de threshold uitkomen. De rest blijft onaangetast.
class DeEsser
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        splitter.prepare (spec);
        splitter.setCutoffFrequency (frequency);
        attackCoeff  = std::exp (-1.0f / (0.0005f * (float) sampleRate)); // 0.5 ms
        releaseCoeff = std::exp (-1.0f / (0.060f  * (float) sampleRate)); // 60 ms
        reset();
    }

    void reset()
    {
        splitter.reset();
        envelope = 0.0f;
        gainReductionDb.store (0.0f);
    }

    void setParameters (float freqHz, float thresholdDb, float rangeDb, bool listenMode)
    {
        frequency = juce::jlimit (1000.0f, (float) sampleRate * 0.45f, freqHz);
        threshold = thresholdDb;
        range = rangeDb;
        listen = listenMode;
        splitter.setCutoffFrequency (frequency);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
        const int numSamples = buffer.getNumSamples();
        float maxGr = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            float low[2] {}, high[2] {};
            float peak = 0.0f;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                splitter.processSample (ch, buffer.getSample (ch, i), low[ch], high[ch]);
                peak = juce::jmax (peak, std::abs (high[ch]));
            }

            // Envelope follower (stereo gelinkt)
            const float coeff = peak > envelope ? attackCoeff : releaseCoeff;
            envelope = peak + coeff * (envelope - peak);

            // Gain reduction: ~4:1 boven de threshold, maximaal 'range' dB
            const float envDb = juce::Decibels::gainToDecibels (envelope, -100.0f);
            const float grDb = juce::jlimit (0.0f, range, (envDb - threshold) * 0.75f);
            const float g = juce::Decibels::decibelsToGain (-grDb);
            maxGr = juce::jmax (maxGr, grDb);

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample (ch, i, listen ? high[ch] : low[ch] + high[ch] * g);
        }

        splitter.snapToZero();
        gainReductionDb.store (maxGr);
    }

    float getGainReductionDb() const { return gainReductionDb.load(); }
    void clearMeter() { gainReductionDb.store (0.0f); }

private:
    juce::dsp::LinkwitzRileyFilter<float> splitter;
    double sampleRate = 44100.0;
    float frequency = 6500.0f, threshold = -30.0f, range = 8.0f;
    bool listen = false;
    float envelope = 0.0f, attackCoeff = 0.0f, releaseCoeff = 0.0f;
    std::atomic<float> gainReductionDb { 0.0f };
};

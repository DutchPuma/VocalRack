#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include "Ducker.h"

// Stereo / ping-pong delay. Het droge signaal blijft altijd op 100%,
// 'level' bepaalt hoeveel echo erbij komt (werkt als een send).
class StereoDelay
{
public:
    static constexpr double maxDelaySeconds = 2.5;

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        delayLine.prepare (spec);
        delayLine.setMaximumDelayInSamples ((int) std::ceil (maxDelaySeconds * sampleRate));
        delaySamples.reset (sampleRate, 0.08); // 80 ms glijden bij tijd-wijziging
        delaySamples.setCurrentAndTargetValue ((float) (0.25 * sampleRate));
        ducker.prepare (sampleRate);
        reset();
    }

    void reset()
    {
        delayLine.reset();
        feedbackState[0] = feedbackState[1] = 0.0f;
        ducker.reset();
    }

    void setParameters (float timeMs, float feedbackPct, float highCutHz, bool pingPongOn, float levelPct, float duckPct)
    {
        ducker.setAmount (duckPct * 0.01f);
        const float maxMs = (float) (maxDelaySeconds * 1000.0) - 10.0f;
        delaySamples.setTargetValue (juce::jlimit (1.0f, maxMs, timeMs) * 0.001f * (float) sampleRate);
        feedback = juce::jlimit (0.0f, 0.95f, feedbackPct * 0.01f);
        level = juce::jlimit (0.0f, 1.0f, levelPct * 0.01f);
        pingPong = pingPongOn;

        const float fc = juce::jlimit (200.0f, (float) sampleRate * 0.45f, highCutHz);
        lpCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fc / (float) sampleRate);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
        const int numSamples = buffer.getNumSamples();
        const bool stereoPingPong = pingPong && numChannels == 2;

        for (int i = 0; i < numSamples; ++i)
        {
            const float d = delaySamples.getNextValue();
            float dry[2] {}, wet[2] {};

            for (int ch = 0; ch < numChannels; ++ch)
            {
                dry[ch] = buffer.getSample (ch, i);
                const float delayed = delayLine.popSample (ch, d);
                // Eén-polige low-pass: elke herhaling wordt iets donkerder
                feedbackState[ch] += lpCoeff * (delayed - feedbackState[ch]);
                wet[ch] = feedbackState[ch];
            }

            if (stereoPingPong)
            {
                const float monoIn = 0.5f * (dry[0] + dry[1]);
                delayLine.pushSample (0, monoIn + feedback * wet[1]);
                delayLine.pushSample (1, feedback * wet[0]);
            }
            else
            {
                for (int ch = 0; ch < numChannels; ++ch)
                    delayLine.pushSample (ch, dry[ch] + feedback * wet[ch]);
            }

            // Ducking: echo's zachter terwijl er gezongen wordt
            const float duck = ducker.process (juce::jmax (std::abs (dry[0]), std::abs (dry[numChannels - 1])));

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample (ch, i, dry[ch] + level * duck * wet[ch]);
        }

        // Denormals voorkomen
        for (auto& s : feedbackState)
            if (std::abs (s) < 1.0e-15f) s = 0.0f;
    }

private:
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;
    juce::SmoothedValue<float> delaySamples;
    double sampleRate = 44100.0;
    float feedback = 0.3f, level = 0.15f, lpCoeff = 0.5f;
    bool pingPong = true;
    float feedbackState[2] {};
    Ducker ducker;
};

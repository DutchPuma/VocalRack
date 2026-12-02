#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include "Ducker.h"

// Stereo / ping-pong delay. Het droge signaal blijft altijd op 100%,
// 'level' bepaalt hoeveel echo erbij komt (werkt als een send).
// Analoog karakter: elke herhaling wordt iets donkerder én zacht verzadigd (hoge feedback
// blijft netjes in plaats van hard te clippen), en de tijd "wiebelt" heel licht zoals tape.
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
        wobblePhase = 0.0;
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
            // Lichte tape-wobble: +-0.15 ms op 0.6 Hz
            const float wobble = 0.15f * 0.001f * (float) sampleRate
                                 * (float) std::sin (juce::MathConstants<double>::twoPi * wobblePhase);
            wobblePhase += 0.6 / sampleRate;
            if (wobblePhase >= 1.0) wobblePhase -= 1.0;

            const float d = juce::jmax (1.0f, delaySamples.getNextValue() + wobble);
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
                delayLine.pushSample (0, monoIn + feedback * saturate (wet[1]));
                delayLine.pushSample (1, feedback * saturate (wet[0]));
            }
            else
            {
                for (int ch = 0; ch < numChannels; ++ch)
                    delayLine.pushSample (ch, dry[ch] + feedback * saturate (wet[ch]));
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
    // Zachte verzadiging in de feedback: onder ~-12 dB vrijwel onhoorbaar
    static float saturate (float x) { return std::tanh (x * 0.8f) / 0.8f; }

    double wobblePhase = 0.0;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine;
    juce::SmoothedValue<float> delaySamples;
    double sampleRate = 44100.0;
    float feedback = 0.3f, level = 0.15f, lpCoeff = 0.5f;
    bool pingPong = true;
    float feedbackState[2] {};
    Ducker ducker;
};

#pragma once

#include <juce_dsp/juce_dsp.h>
#include "../Utils.h"
#include "Ducker.h"

// Reverb als "send": het droge signaal blijft staan, de galm komt erbij.
// Pre-delay houdt de stem helder, de low cut haalt modder uit de galm.
class VocalReverb
{
public:
    static constexpr double maxPreDelaySeconds = 0.25;

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;

        reverb.prepare (spec);

        preDelay.prepare (spec);
        preDelay.setMaximumDelayInSamples ((int) std::ceil (maxPreDelaySeconds * sampleRate));
        preDelaySamples.reset (sampleRate, 0.08);
        preDelaySamples.setCurrentAndTargetValue (0.0f);

        updateLowCut (lowCutHz, true);
        lowCut.prepare (spec);

        wetBuffer.setSize ((int) spec.numChannels, (int) spec.maximumBlockSize, false, true, true);
        ducker.prepare (sampleRate);
        reset();
    }

    void reset()
    {
        reverb.reset();
        preDelay.reset();
        lowCut.reset();
        ducker.reset();
    }

    void setParameters (float preDelayMs, float sizePct, float dampingPct, float widthPct, float lowCutFreq, float levelPct, float duckPct)
    {
        ducker.setAmount (duckPct * 0.01f);
        const float maxMs = (float) (maxPreDelaySeconds * 1000.0) - 5.0f;
        preDelaySamples.setTargetValue (juce::jlimit (0.0f, maxMs, preDelayMs) * 0.001f * (float) sampleRate);

        juce::dsp::Reverb::Parameters p;
        p.roomSize   = juce::jlimit (0.0f, 1.0f, sizePct * 0.01f);
        p.damping    = juce::jlimit (0.0f, 1.0f, dampingPct * 0.01f);
        p.width      = juce::jlimit (0.0f, 1.0f, widthPct * 0.01f);
        p.wetLevel   = 0.5f;
        p.dryLevel   = 0.0f; // alleen galm, het droge signaal tellen we zelf op
        p.freezeMode = 0.0f;
        reverb.setParameters (p);

        level = juce::jlimit (0.0f, 1.0f, levelPct * 0.01f);
        updateLowCut (lowCutFreq, false);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
        const int numSamples = buffer.getNumSamples();

        wetBuffer.setSize (numChannels, numSamples, false, false, true);

        // 1) Kopie met pre-delay
        for (int i = 0; i < numSamples; ++i)
        {
            const float d = preDelaySamples.getNextValue();
            for (int ch = 0; ch < numChannels; ++ch)
            {
                preDelay.pushSample (ch, buffer.getSample (ch, i));
                wetBuffer.setSample (ch, i, preDelay.popSample (ch, d));
            }
        }

        // 2) Galm + low cut op alleen het natte signaal
        juce::dsp::AudioBlock<float> block (wetBuffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        reverb.process (context);
        lowCut.process (context);

        // 3) Bij het droge signaal optellen, met ducking (galm zachter terwijl er gezongen wordt)
        for (int i = 0; i < numSamples; ++i)
        {
            float dryPeak = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                dryPeak = juce::jmax (dryPeak, std::abs (buffer.getSample (ch, i)));

            const float g = level * ducker.process (dryPeak);
            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample (ch, i, buffer.getSample (ch, i) + g * wetBuffer.getSample (ch, i));
        }
    }

private:
    void updateLowCut (float hz, bool force)
    {
        hz = juce::jlimit (20.0f, (float) sampleRate * 0.45f, hz);
        if (! force && sameValue (hz, lowCutHz))
            return;

        lowCutHz = hz;
        *lowCut.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, lowCutHz, 0.707f);
    }

    juce::dsp::Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> preDelay;
    juce::SmoothedValue<float> preDelaySamples;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> lowCut;
    juce::AudioBuffer<float> wetBuffer;
    Ducker ducker;

    double sampleRate = 44100.0;
    float lowCutHz = 250.0f, level = 0.15f;
};

#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>

// Doubler: maakt van één stem een brede "dubbele" take.
// Twee kopieën met een korte, langzaam bewegende vertraging (en daardoor een heel klein
// beetje toonhoogte-verschil), één links en één rechts. De originele stem blijft in het midden.
//   Amount = hoe hard de kopieën erbij komen
//   Width  = hoe ver ze naar links/rechts staan
//   Detune = hoeveel ze "zweven" t.o.v. de originele stem
// In mono vallen de kopieën niet weg tegen het origineel: ze zijn van elkaar en van het
// origineel verschillend (andere vertraging), dus er ontstaat geen kamfilter-gat.
class Doubler
{
public:
    static constexpr double maxDelaySeconds = 0.05;

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        juce::dsp::ProcessSpec voices { spec.sampleRate, spec.maximumBlockSize, 2 };
        delayLine.prepare (voices);
        delayLine.setMaximumDelayInSamples ((int) std::ceil (maxDelaySeconds * sampleRate) + 4);
        amount.reset (sampleRate, 0.05);
        width.reset (sampleRate, 0.05);
        reset();
    }

    void reset()
    {
        delayLine.reset();
        phase[0] = 0.0;
        phase[1] = 0.37; // de twee stemmen bewegen niet gelijk op
        hpState[0] = hpState[1] = 0.0f;
        hpIn[0] = hpIn[1] = 0.0f;
    }

    void setParameters (float amountPct, float widthPct, float detunePct)
    {
        amount.setTargetValue (juce::jlimit (0.0f, 1.0f, amountPct * 0.01f));
        width.setTargetValue (juce::jlimit (0.0f, 1.0f, widthPct * 0.01f));
        depthMs = 0.2f + 2.3f * juce::jlimit (0.0f, 1.0f, detunePct * 0.01f);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
        const int numSamples = buffer.getNumSamples();
        const float msToSamples = 0.001f * (float) sampleRate;

        // Elke stem eigen basisvertraging en eigen (langzame) LFO-snelheid
        const float baseMs[2]   { 17.0f, 23.0f };
        const double rateHz[2]  { 0.43, 0.61 };
        const float hpCoeff = std::exp (-juce::MathConstants<float>::twoPi * 150.0f / (float) sampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            float mono = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                mono += buffer.getSample (ch, i);
            mono /= (float) numChannels;

            float voice[2];
            for (int v = 0; v < 2; ++v)
            {
                // Low cut op de kopieën: de stem blijft strak in het laag
                const float hp = hpCoeff * (hpState[v] + mono - hpIn[v]);
                hpIn[v] = mono;
                hpState[v] = hp;

                delayLine.pushSample (v, hp);

                const float lfo = (float) std::sin (juce::MathConstants<double>::twoPi * phase[v]);
                phase[v] += rateHz[v] / sampleRate;
                if (phase[v] >= 1.0) phase[v] -= 1.0;

                const float d = (baseMs[v] + depthMs * 0.5f * (1.0f + lfo)) * msToSamples;
                voice[v] = delayLine.popSample (v, d);
            }

            const float a = amount.getNextValue() * 0.7f;
            const float w = width.getNextValue();

            if (numChannels == 2)
            {
                // Stem 0 naar links, stem 1 naar rechts; bij width 0 allebei in het midden
                const float nearGain = 0.5f * (1.0f + w), farGain = 0.5f * (1.0f - w);
                const float l = voice[0] * nearGain + voice[1] * farGain;
                const float r = voice[1] * nearGain + voice[0] * farGain;
                buffer.setSample (0, i, buffer.getSample (0, i) + a * l);
                buffer.setSample (1, i, buffer.getSample (1, i) + a * r);
            }
            else
            {
                buffer.setSample (0, i, buffer.getSample (0, i) + a * 0.5f * (voice[0] + voice[1]));
            }
        }

        for (auto& s : hpState)
            if (std::abs (s) < 1.0e-15f) s = 0.0f;
    }

private:
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLine;
    juce::SmoothedValue<float> amount, width;
    double sampleRate = 44100.0;
    double phase[2] { 0.0, 0.37 };
    float depthMs = 1.0f;
    float hpState[2] {}, hpIn[2] {};
};

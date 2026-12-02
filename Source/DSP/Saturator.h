#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <memory>

// Saturatie voor warmte en "aanwezigheid":
//   Tape = zachte, symmetrische verzadiging (oneven harmonischen)
//   Tube = asymmetrisch, warmer (ook even harmonischen)
// - 2x oversampling tegen aliasing (scherpe, digitale randjes)
// - auto-gain: stille stukken blijven even luid, alleen pieken worden "ingedrukt"
// - Tone = high cut op het verzadigde signaal, Mix = droog/nat
class Saturator
{
public:
    enum class Type { tape = 0, tube = 1 };

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        numChannels = (int) spec.numChannels;

        oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
            spec.numChannels, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
        oversampling->initProcessing (spec.maximumBlockSize);

        dryBuffer.setSize ((int) spec.numChannels, (int) spec.maximumBlockSize, false, true, true);

        driveGain.reset (sampleRate * 2.0, 0.05);
        mix.reset (sampleRate, 0.05);
        outGain.reset (sampleRate, 0.05);

        // DC-blocker (Tube maakt een beetje DC door de asymmetrie)
        dcCoeff = 1.0f - (juce::MathConstants<float>::twoPi * 10.0f / (float) sampleRate);

        reset();
    }

    void reset()
    {
        if (oversampling != nullptr)
            oversampling->reset();

        toneState.fill (0.0f);
        dcX.fill (0.0f);
        dcY.fill (0.0f);
    }

    void setParameters (Type newType, float driveDb, float toneHz, float mixPct, float outDb)
    {
        type = newType;
        driveGain.setTargetValue (juce::Decibels::decibelsToGain (driveDb));
        mix.setTargetValue (juce::jlimit (0.0f, 1.0f, mixPct * 0.01f));
        outGain.setTargetValue (juce::Decibels::decibelsToGain (outDb));

        const float fc = juce::jlimit (500.0f, (float) sampleRate * 0.45f, toneHz);
        toneCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fc / (float) sampleRate);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int chans = juce::jmin (buffer.getNumChannels(), numChannels);
        const int numSamples = buffer.getNumSamples();

        // Droog signaal bewaren voor de mix
        dryBuffer.setSize (chans, numSamples, false, false, true);
        for (int ch = 0; ch < chans; ++ch)
            dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

        // 1) Verzadigen op dubbele samplerate
        juce::dsp::AudioBlock<float> block (buffer);
        auto sub = block.getSubsetChannelBlock (0, (size_t) chans);
        auto up = oversampling->processSamplesUp (sub);

        const int upSamples = (int) up.getNumSamples();
        for (int i = 0; i < upSamples; ++i)
        {
            const float drive = driveGain.getNextValue();
            const float makeup = 1.0f / drive; // auto-gain

            for (int ch = 0; ch < chans; ++ch)
            {
                float* d = up.getChannelPointer ((size_t) ch);
                d[i] = shape (d[i] * drive) * makeup;
            }
        }

        oversampling->processSamplesDown (sub);

        // 2) Tone, DC-blocker, mix en output
        for (int i = 0; i < numSamples; ++i)
        {
            const float m = mix.getNextValue();
            const float out = outGain.getNextValue();

            for (int ch = 0; ch < chans; ++ch)
            {
                const auto c = (size_t) ch;
                float wet = buffer.getSample (ch, i);

                toneState[c] += toneCoeff * (wet - toneState[c]);
                wet = toneState[c];

                const float y = wet - dcX[c] + dcCoeff * dcY[c];
                dcX[c] = wet;
                dcY[c] = y;

                const float dry = dryBuffer.getSample (ch, i);
                buffer.setSample (ch, i, (dry * (1.0f - m) + y * m) * out);
            }
        }
    }

private:
    float shape (float x) const
    {
        if (type == Type::tube)
        {
            // Asymmetrisch: positieve kant iets eerder verzadigd dan de negatieve
            const float biased = x + 0.15f * x * x;
            return x >= 0.0f ? std::tanh (biased) : std::tanh (x * 0.9f) / 0.9f;
        }

        return std::tanh (x);
    }

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::AudioBuffer<float> dryBuffer;

    Type type = Type::tape;
    juce::SmoothedValue<float> driveGain { 1.0f }, mix { 1.0f }, outGain { 1.0f };
    float toneCoeff = 0.5f, dcCoeff = 0.999f;
    std::array<float, 2> toneState {}, dcX {}, dcY {};

    double sampleRate = 44100.0;
    int numChannels = 2;
};

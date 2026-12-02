#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include "../Utils.h"

// 7-bands EQ. Standaard: Low Cut | Low Shelf | Bell 1 | Bell 2 | Bell 3 | High Shelf | High Cut,
// maar elke band kan elk filtertype krijgen (zoals Parametric EQ 2).
// Elke band heeft aan/uit, type, frequentie, gain en Q.
class VocalEQ
{
public:
    static constexpr int numBands = 7;

    // Zelfde volgorde als eqTypeNames in Parameters.h
    enum class BandType { lowCut = 0, lowShelf, bell, notch, bandPass, highShelf, highCut };

    static BandType typeFromIndex (int index) { return (BandType) juce::jlimit (0, 6, index); }

    // Alleen shelves en bells hebben een gain-knop die iets doet
    static bool usesGain (BandType t)
    {
        return t == BandType::lowShelf || t == BandType::bell || t == BandType::highShelf;
    }

    struct Band
    {
        bool on = true;
        BandType type = BandType::bell;
        float freq = 1000.0f;
        float gainDb = 0.0f;
        float q = 0.707f;

        bool operator== (const Band& o) const { return on == o.on && type == o.type && sameValue (freq, o.freq) && sameValue (gainDb, o.gainDb) && sameValue (q, o.q); }
        bool operator!= (const Band& o) const { return ! (*this == o); }
    };

    using Settings = std::array<Band, numBands>;
    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    // Wordt door de DSP én door de grafiek gebruikt, zodat de curve precies klopt met wat je hoort.
    static Coeffs::Ptr makeCoefficients (int band, const Band& b, double sampleRate)
    {
        juce::ignoreUnused (band);
        const float f = juce::jlimit (10.0f, (float) sampleRate * 0.49f, b.freq);
        const float q = juce::jlimit (0.1f, 18.0f, b.q);
        const float g = juce::Decibels::decibelsToGain (b.gainDb);

        switch (b.type)
        {
            case BandType::lowCut:    return Coeffs::makeHighPass (sampleRate, f, q);
            case BandType::lowShelf:  return Coeffs::makeLowShelf (sampleRate, f, juce::jlimit (0.3f, 2.0f, q), g);
            case BandType::bell:      return Coeffs::makePeakFilter (sampleRate, f, q, g);
            case BandType::notch:     return Coeffs::makeNotch (sampleRate, f, q);
            case BandType::bandPass:  return Coeffs::makeBandPass (sampleRate, f, q);
            case BandType::highShelf: return Coeffs::makeHighShelf (sampleRate, f, juce::jlimit (0.3f, 2.0f, q), g);
            case BandType::highCut:   return Coeffs::makeLowPass (sampleRate, f, q);
        }

        return Coeffs::makeAllPass (sampleRate, f);
    }

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;

        for (int i = 0; i < numBands; ++i)
        {
            auto& filter = filters[(size_t) i];
            *filter.state = *makeCoefficients (i, current[(size_t) i], sampleRate); // eerst coëfficiënten, dan prepare
            filter.prepare (spec);
        }
    }

    void reset()
    {
        for (auto& f : filters)
            f.reset();
    }

    void setSettings (const Settings& s)
    {
        for (int i = 0; i < numBands; ++i)
        {
            const auto& next = s[(size_t) i];
            auto& prev = current[(size_t) i];
            auto& filter = filters[(size_t) i];

            if ((next.on && ! prev.on) || next.type != prev.type)
                filter.reset(); // geen oude filterstaat als een band aangaat of van type wisselt

            if (next.type != prev.type || ! sameValue (next.freq, prev.freq)
                || ! sameValue (next.gainDb, prev.gainDb) || ! sameValue (next.q, prev.q))
                *filter.state = *makeCoefficients (i, next, sampleRate);

            prev = next;
        }
    }

    void process (const juce::dsp::ProcessContextReplacing<float>& context)
    {
        for (int i = 0; i < numBands; ++i)
            if (current[(size_t) i].on)
                filters[(size_t) i].process (context);
    }

private:
    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, Coeffs>;

    std::array<Filter, numBands> filters;
    Settings current {};
    double sampleRate = 44100.0;
};

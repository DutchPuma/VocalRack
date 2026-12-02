#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include "../Utils.h"

// 7-bands EQ. Standaard: Low Cut | Low Shelf | Bell 1 | Bell 2 | Bell 3 | High Shelf | High Cut,
// maar elke band kan elk filtertype krijgen (zoals Parametric EQ 2).
// Elke band heeft aan/uit, type, frequentie, gain en Q.
// Low/High Cut bestaan in 12, 24 en 48 dB per octaaf: 1, 2 of 4 Butterworth-trappen achter elkaar.
class VocalEQ
{
public:
    static constexpr int numBands = 7;
    static constexpr int maxStages = 4; // 48 dB/oct = 4 trappen van 12 dB

    // Zelfde volgorde als eqTypeNames in Parameters.h (steile cuts achteraan, zodat oude projecten kloppen)
    enum class BandType { lowCut = 0, lowShelf, bell, notch, bandPass, highShelf, highCut,
                          lowCut24, lowCut48, highCut24, highCut48 };
    static constexpr int numTypes = 11;

    static BandType typeFromIndex (int index) { return (BandType) juce::jlimit (0, numTypes - 1, index); }

    // Alleen shelves en bells hebben een gain-knop die iets doet
    static bool usesGain (BandType t)
    {
        return t == BandType::lowShelf || t == BandType::bell || t == BandType::highShelf;
    }

    static bool isLowCut (BandType t)  { return t == BandType::lowCut  || t == BandType::lowCut24  || t == BandType::lowCut48; }
    static bool isHighCut (BandType t) { return t == BandType::highCut || t == BandType::highCut24 || t == BandType::highCut48; }

    // Aantal filtertrappen voor dit type
    static int numStagesFor (BandType t)
    {
        if (t == BandType::lowCut24 || t == BandType::highCut24) return 2;
        if (t == BandType::lowCut48 || t == BandType::highCut48) return 4;
        return 1;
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

    // De filtertrappen van één band
    struct Stages
    {
        std::array<Coeffs::Ptr, maxStages> coeffs;
        int count = 0;

        double getMagnitudeForFrequency (double freq, double sampleRate) const
        {
            double m = 1.0;
            for (int i = 0; i < count; ++i)
                m *= coeffs[(size_t) i]->getMagnitudeForFrequency (freq, sampleRate);
            return m;
        }
    };

    // Wordt door de DSP én door de grafiek gebruikt, zodat de curve precies klopt met wat je hoort.
    static Stages makeStages (const Band& b, double sampleRate)
    {
        const float f = juce::jlimit (10.0f, (float) sampleRate * 0.49f, b.freq);
        const float q = juce::jlimit (0.1f, 18.0f, b.q);
        const float g = juce::Decibels::decibelsToGain (b.gainDb);

        Stages s;

        if (isLowCut (b.type) || isHighCut (b.type))
        {
            // Butterworth-Q's per trap; de laatste trap krijgt de Q-knop mee als "resonantie" (Q 0.71 = netjes plat)
            static constexpr float q24[] { 0.5412f, 1.3066f };
            static constexpr float q48[] { 0.5098f, 0.6013f, 0.9000f, 2.5629f };
            const int n = numStagesFor (b.type);
            const float resonance = q / 0.7071f;

            for (int i = 0; i < n; ++i)
            {
                float stageQ = q;
                if (n == 2) stageQ = q24[i];
                if (n == 4) stageQ = q48[i];
                if (n > 1 && i == n - 1)
                    stageQ = juce::jlimit (0.1f, 18.0f, stageQ * resonance);

                s.coeffs[(size_t) i] = isLowCut (b.type) ? Coeffs::makeHighPass (sampleRate, f, stageQ)
                                                         : Coeffs::makeLowPass  (sampleRate, f, stageQ);
            }

            s.count = n;
            return s;
        }

        s.count = 1;
        switch (b.type)
        {
            case BandType::lowShelf:  s.coeffs[0] = Coeffs::makeLowShelf (sampleRate, f, juce::jlimit (0.3f, 2.0f, q), g); break;
            case BandType::bell:      s.coeffs[0] = Coeffs::makePeakFilter (sampleRate, f, q, g); break;
            case BandType::notch:     s.coeffs[0] = Coeffs::makeNotch (sampleRate, f, q); break;
            case BandType::bandPass:  s.coeffs[0] = Coeffs::makeBandPass (sampleRate, f, q); break;
            case BandType::highShelf: s.coeffs[0] = Coeffs::makeHighShelf (sampleRate, f, juce::jlimit (0.3f, 2.0f, q), g); break;
            case BandType::lowCut:
            case BandType::highCut:
            case BandType::lowCut24:
            case BandType::lowCut48:
            case BandType::highCut24:
            case BandType::highCut48: s.coeffs[0] = Coeffs::makeAllPass (sampleRate, f); break; // hierboven al afgehandeld
        }
        return s;
    }

    // Solo: hoe smal het luisterfilter is. Bij bells/notch/band pass volgt het de Q van de band,
    // bij shelves en cuts luister je ongeveer een octaaf rond de hoekfrequentie.
    static float soloQ (const Band& b)
    {
        if (b.type == BandType::bell || b.type == BandType::notch || b.type == BandType::bandPass)
            return juce::jlimit (0.5f, 12.0f, b.q);

        return 1.4f;
    }

    // Breedte van het solo-filter in octaven (voor de grafiek)
    static float soloOctaves (const Band& b)
    {
        const float q = soloQ (b);
        return 2.0f * std::asinh (1.0f / (2.0f * q)) / std::log (2.0f);
    }

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;

        for (int i = 0; i < numBands; ++i)
        {
            const auto stages = makeStages (current[(size_t) i], sampleRate);
            numStages[(size_t) i] = stages.count;

            for (int j = 0; j < maxStages; ++j)
            {
                auto& filter = filters[(size_t) i][(size_t) j];
                // eerst coëfficiënten, dan prepare (ongebruikte trappen krijgen een neutraal filter)
                *filter.state = j < stages.count ? *stages.coeffs[(size_t) j] : *Coeffs::makeAllPass (sampleRate, 1000.0f);
                filter.prepare (spec);
            }
        }
    }

    void reset()
    {
        for (auto& band : filters)
            for (auto& f : band)
                f.reset();
    }

    void setSettings (const Settings& s)
    {
        for (int i = 0; i < numBands; ++i)
        {
            const auto& next = s[(size_t) i];
            auto& prev = current[(size_t) i];
            auto& band = filters[(size_t) i];

            if ((next.on && ! prev.on) || next.type != prev.type)
                for (auto& f : band)
                    f.reset(); // geen oude filterstaat als een band aangaat of van type wisselt

            if (next.type != prev.type || ! sameValue (next.freq, prev.freq)
                || ! sameValue (next.gainDb, prev.gainDb) || ! sameValue (next.q, prev.q))
            {
                const auto stages = makeStages (next, sampleRate);
                numStages[(size_t) i] = stages.count;
                for (int j = 0; j < stages.count; ++j)
                    *band[(size_t) j].state = *stages.coeffs[(size_t) j];
            }

            prev = next;
        }
    }

    void process (const juce::dsp::ProcessContextReplacing<float>& context)
    {
        for (int i = 0; i < numBands; ++i)
            if (current[(size_t) i].on)
                for (int j = 0; j < numStages[(size_t) i]; ++j)
                    filters[(size_t) i][(size_t) j].process (context);
    }

private:
    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, Coeffs>;

    std::array<std::array<Filter, maxStages>, numBands> filters;
    std::array<int, numBands> numStages {};
    Settings current {};
    double sampleRate = 44100.0;
};

//==============================================================================
// Band solo: je hoort alleen het frequentiegebied van één band (om resonanties en
// vervelende frequenties te zoeken). Twee band-pass filters achter elkaar voor een steile flank.
// Gebruik: setBand() aan het begin van het blok, capture() direct na de EQ,
// mixInto() aan het eind van de keten. In/uit loopt met een korte fade, zodat er niets klikt.
class EQBandSolo
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        buffer.setSize ((int) spec.numChannels, (int) spec.maximumBlockSize);

        for (auto& f : filters)
        {
            *f.state = *VocalEQ::Coeffs::makeBandPass (sampleRate, freq, q);
            f.prepare (spec);
        }

        mix.reset (sampleRate, 0.04);
        mix.setCurrentAndTargetValue (active ? 1.0f : 0.0f);
    }

    // band < 0 = geen solo
    void setBand (int band, const VocalEQ::Settings& settings)
    {
        if (band < 0 || band >= VocalEQ::numBands)
        {
            active = false;
            mix.setTargetValue (0.0f);
            return;
        }

        const auto& b = settings[(size_t) band];
        const float newFreq = juce::jlimit (20.0f, (float) sampleRate * 0.45f, b.freq);
        const float newQ = VocalEQ::soloQ (b);

        const bool wasSilent = ! active && ! mix.isSmoothing();
        if (wasSilent)
            for (auto& f : filters)
                f.reset(); // schone start, geen oude filterstaat

        if (wasSilent || ! sameValue (newFreq, freq) || ! sameValue (newQ, q))
        {
            freq = newFreq;
            q = newQ;
            for (auto& f : filters)
                *f.state = *VocalEQ::Coeffs::makeBandPass (sampleRate, freq, q);
        }

        active = true;
        mix.setTargetValue (1.0f);
    }

    bool isRunning() const { return active || mix.isSmoothing(); }

    // Kopie van het signaal (na de EQ) door het solo-filter halen
    void capture (const juce::AudioBuffer<float>& source)
    {
        captured = 0;
        if (! isRunning())
            return;

        const int n = source.getNumSamples();
        const int numCh = juce::jmin (source.getNumChannels(), buffer.getNumChannels());
        if (n > buffer.getNumSamples())
            buffer.setSize (buffer.getNumChannels(), n, false, false, true); // groter blok dan verwacht (zeldzaam)

        for (int ch = 0; ch < numCh; ++ch)
            buffer.copyFrom (ch, 0, source, ch, 0, n);

        auto block = juce::dsp::AudioBlock<float> (buffer).getSubBlock (0, (size_t) n).getSubsetChannelBlock (0, (size_t) numCh);
        for (auto& f : filters)
            f.process (juce::dsp::ProcessContextReplacing<float> (block));

        captured = n;
        capturedChannels = numCh;
    }

    // Eind van de keten: overvloeien van het normale geluid naar alleen de soloband
    void mixInto (juce::AudioBuffer<float>& dest)
    {
        if (captured == 0 || captured != dest.getNumSamples())
            return;

        const int numCh = dest.getNumChannels();
        for (int i = 0; i < captured; ++i)
        {
            const float m = mix.getNextValue();
            for (int ch = 0; ch < numCh; ++ch)
            {
                const float solo = ch < capturedChannels ? buffer.getSample (ch, i) : 0.0f;
                auto* d = dest.getWritePointer (ch);
                d[i] = d[i] * (1.0f - m) + solo * m;
            }
        }

        captured = 0;
    }

private:
    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, VocalEQ::Coeffs>;

    std::array<Filter, 2> filters;
    juce::AudioBuffer<float> buffer;
    juce::SmoothedValue<float> mix;
    double sampleRate = 44100.0;
    float freq = 1000.0f, q = 1.0f;
    bool active = false;
    int captured = 0, capturedChannels = 0;
};

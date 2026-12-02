#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>

// 3-bands compressor met VRIJE bandgrenzen (zoals Fruity Multiband):
// elke band heeft een eigen begin (From) en eind (To). Banden mogen elkaar raken,
// overlappen (dan worden die frequenties door beide banden gecomprimeerd) of een gat
// laten (daar wordt niets gecomprimeerd).
//
// Werking ("delta-methode", zoals een dynamische EQ):
//   band  = het stuk tussen From en To (Linkwitz-Riley 24 dB/oct high pass + low pass)
//   uit   = in + som over de banden van band * (gain - 1)
// Zonder compressie is gain = 1, dus komt het signaal er exact onveranderd uit.
//
// Per band: A = actief, M = mute (band eruit), B = bypass (band doet niets).
// Mix = parallelle compressie. Daarna: output gain en een optionele limiter.
class MultibandCompressor
{
public:
    static constexpr int numBands = 3;

    enum class Mode { active = 0, mute = 1, bypass = 2 };

    struct BandSettings
    {
        float thresholdDb = -20.0f;
        float ratio = 3.0f;
        float kneeDb = 6.0f;
        float attackMs = 10.0f;
        float releaseMs = 120.0f;
        float makeupDb = 0.0f;
        float fromHz = 20.0f;
        float toHz = 20000.0f;
        Mode mode = Mode::active;
    };

    // De grenzen zoals de DSP ze echt gebruikt (binnen het bereik van de samplerate,
    // en het eind altijd iets boven het begin). Ook gebruikt door de grafiek.
    static std::pair<float, float> effectiveRange (float fromHz, float toHz, double sampleRate)
    {
        const float maxF = juce::jmin (20000.0f, (float) sampleRate * 0.45f);
        const float from = juce::jlimit (20.0f, maxF / 1.05f, fromHz);
        const float to = juce::jlimit (from * 1.05f, maxF, toHz);
        return { from, to };
    }

    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;

        for (size_t b = 0; b < (size_t) numBands; ++b)
        {
            highPass[b].prepare (spec);
            lowPass[b].prepare (spec);
            highPass[b].setType (juce::dsp::LinkwitzRileyFilterType::highpass);
            lowPass[b].setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
            setBand ((int) b, settings[b]);
            bandBuffers[b].setSize ((int) spec.numChannels, (int) spec.maximumBlockSize, false, true, true);
        }

        outputGain.reset (sampleRate, 0.05);
        limiterRelease = std::exp (-1.0f / (0.080f * (float) sampleRate)); // 80 ms

        reset();
    }

    void reset()
    {
        for (size_t b = 0; b < (size_t) numBands; ++b)
        {
            highPass[b].reset();
            lowPass[b].reset();
            grState[b] = 0.0f;
        }

        limiterEnv = 1.0f;
        clearMeters();
    }

    void setBand (int band, const BandSettings& s)
    {
        const auto b = (size_t) band;

        // Komt een band terug uit bypass: oude filterstaat weg, anders een tik
        if (settings[b].mode == Mode::bypass && s.mode != Mode::bypass)
        {
            highPass[b].reset();
            lowPass[b].reset();
            grState[b] = 0.0f;
        }

        settings[b] = s;
        attackCoeff[b]  = std::exp (-1.0f / (juce::jmax (0.05f, s.attackMs)  * 0.001f * (float) sampleRate));
        releaseCoeff[b] = std::exp (-1.0f / (juce::jmax (1.0f,  s.releaseMs) * 0.001f * (float) sampleRate));
        makeupGain[b] = juce::Decibels::decibelsToGain (s.makeupDb);

        const auto range = effectiveRange (s.fromHz, s.toHz, sampleRate);
        highPass[b].setCutoffFrequency (range.first);
        lowPass[b].setCutoffFrequency (range.second);
    }

    void setMix (float mix01) { mix = juce::jlimit (0.0f, 1.0f, mix01); }

    void setOutput (float gainDb, bool limiterOn)
    {
        outputGain.setTargetValue (juce::Decibels::decibelsToGain (gainDb));
        limiter = limiterOn;
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();

        // 1) Elke band apart uit het (originele) signaal filteren
        for (size_t b = 0; b < (size_t) numBands; ++b)
        {
            auto& band = bandBuffers[b];
            band.setSize (numChannels, numSamples, false, false, true);

            if (settings[b].mode == Mode::bypass)
                continue;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float* in = buffer.getReadPointer (ch);
                float* out = band.getWritePointer (ch);

                for (int i = 0; i < numSamples; ++i)
                    out[i] = lowPass[b].processSample (ch, highPass[b].processSample (ch, in[i]));
            }
        }

        // 2) Per band de gain berekenen en het verschil bij het signaal optellen
        for (size_t b = 0; b < (size_t) numBands; ++b)
        {
            const auto mode = settings[b].mode;

            if (mode == Mode::bypass)
            {
                gainReductionDb[b].store (0.0f);
                continue;
            }

            if (mode == Mode::mute)
            {
                // Band eruit: uit = in - band
                for (int ch = 0; ch < numChannels; ++ch)
                    buffer.addFrom (ch, 0, bandBuffers[b], ch, 0, numSamples, -1.0f);
                gainReductionDb[b].store (0.0f);
                continue;
            }

            compressBandInto (b, buffer, numChannels, numSamples);
        }

        // 3) Output gain + limiter
        outputGain.applyGain (buffer, numSamples);

        if (limiter)
            applyLimiter (buffer, numChannels, numSamples);

        for (size_t b = 0; b < (size_t) numBands; ++b)
        {
            highPass[b].snapToZero();
            lowPass[b].snapToZero();
        }
    }

    float getGainReductionDb (int band) const { return gainReductionDb[(size_t) band].load(); }

    void clearMeters()
    {
        for (auto& g : gainReductionDb)
            g.store (0.0f);
    }

private:
    using LRFilter = juce::dsp::LinkwitzRileyFilter<float>;

    // Hoeveel dB gain reduction bij een bepaald niveau (met zachte knie)
    static float gainComputer (float levelDb, float thresholdDb, float ratio, float kneeDb)
    {
        const float over = levelDb - thresholdDb;
        const float slope = 1.0f - 1.0f / juce::jmax (1.0f, ratio);

        if (kneeDb > 0.0f && std::abs (over) <= kneeDb * 0.5f)
        {
            const float x = over + kneeDb * 0.5f;
            return slope * x * x / (2.0f * kneeDb);
        }

        return over > 0.0f ? slope * over : 0.0f;
    }

    void compressBandInto (size_t b, juce::AudioBuffer<float>& buffer, int numChannels, int numSamples)
    {
        const auto& s = settings[b];
        auto& state = grState[b];
        auto& band = bandBuffers[b];
        float maxGr = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            // Stereo gelinkt: het luidste kanaal van deze band bepaalt de compressie
            float peak = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                peak = juce::jmax (peak, std::abs (band.getSample (ch, i)));

            const float levelDb = juce::Decibels::gainToDecibels (peak, -120.0f);
            const float target = gainComputer (levelDb, s.thresholdDb, s.ratio, s.kneeDb);
            const float coeff = target > state ? attackCoeff[b] : releaseCoeff[b];
            state = target + coeff * (state - target);

            // Parallel (mix) en make-up, daarna alleen het verschil optellen
            const float compressed = juce::Decibels::decibelsToGain (-state) * makeupGain[b];
            const float g = mix * compressed + (1.0f - mix);
            const float delta = g - 1.0f;

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample (ch, i, buffer.getSample (ch, i) + band.getSample (ch, i) * delta);

            maxGr = juce::jmax (maxGr, state);
        }

        gainReductionDb[b].store (maxGr);
    }

    // Eenvoudige peak-limiter op -0.3 dBFS: direct omlaag, rustig terug
    void applyLimiter (juce::AudioBuffer<float>& buffer, int numChannels, int numSamples)
    {
        const float ceiling = 0.966f;

        for (int i = 0; i < numSamples; ++i)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                peak = juce::jmax (peak, std::abs (buffer.getSample (ch, i)));

            const float target = peak > ceiling ? ceiling / peak : 1.0f;
            limiterEnv = target < limiterEnv ? target : target + limiterRelease * (limiterEnv - target);

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample (ch, i, buffer.getSample (ch, i) * limiterEnv);
        }
    }

    std::array<LRFilter, numBands> highPass, lowPass;
    std::array<juce::AudioBuffer<float>, numBands> bandBuffers;

    std::array<BandSettings, numBands> settings {};
    std::array<float, numBands> attackCoeff { 0.9f, 0.9f, 0.9f };
    std::array<float, numBands> releaseCoeff { 0.999f, 0.999f, 0.999f };
    std::array<float, numBands> makeupGain { 1.0f, 1.0f, 1.0f };
    std::array<float, numBands> grState {};
    std::array<std::atomic<float>, numBands> gainReductionDb {};

    juce::SmoothedValue<float> outputGain { 1.0f };
    bool limiter = false;
    float mix = 1.0f;
    float limiterEnv = 1.0f, limiterRelease = 0.999f;

    double sampleRate = 44100.0;
};

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

// Lock-free doorgeefluik van de audio-thread naar de UI (voor de spectrum-analyzer).
// De audio schrijft een mono-mix, de grafiek leest het ~30x per seconde uit.
// Is de buffer vol (bijv. als het venster dicht is), dan wordt er gewoon niets meer bijgeschreven.
class SpectrumFifo
{
public:
    static constexpr int capacity = 32768;

    void push (const juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int chans = juce::jmin (2, buffer.getNumChannels());
        if (chans == 0 || numSamples == 0)
            return;

        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToWrite (numSamples, start1, size1, start2, size2);

        auto write = [&] (int start, int count, int offset)
        {
            for (int i = 0; i < count; ++i)
            {
                float v = 0.0f;
                for (int ch = 0; ch < chans; ++ch)
                    v += buffer.getSample (ch, offset + i);
                data[(size_t) (start + i)] = v / (float) chans;
            }
        };

        if (size1 > 0) write (start1, size1, 0);
        if (size2 > 0) write (start2, size2, size1);
        fifo.finishedWrite (size1 + size2);
    }

    int pull (float* dest, int maxSamples)
    {
        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToRead (maxSamples, start1, size1, start2, size2);

        for (int i = 0; i < size1; ++i) dest[i] = data[(size_t) (start1 + i)];
        for (int i = 0; i < size2; ++i) dest[size1 + i] = data[(size_t) (start2 + i)];

        fifo.finishedRead (size1 + size2);
        return size1 + size2;
    }

private:
    juce::AbstractFifo fifo { capacity };
    std::vector<float> data = std::vector<float> ((size_t) capacity, 0.0f);
};

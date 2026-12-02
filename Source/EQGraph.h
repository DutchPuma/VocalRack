#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <vector>

#include "PluginProcessor.h"

// Visuele EQ: frequentie-raster met de totale curve, 7 sleepbare bolletjes
// en daarachter een live spectrum-analyzer (het geluid na de EQ).
//   Slepen             = frequentie (links/rechts) en gain (omhoog/omlaag)
//   Scrollen op bolletje = Q (breedte)
//   Dubbelklik          = band aan/uit
//   Rechtsklik          = menu: filtertype kiezen, aan/uit, reset
//   Alt-klik            = band terug naar standaard
//   Shift + slepen      = band solo zolang je vasthoudt (frequenties afscannen)
class EQGraph : public juce::Component
{
public:
    explicit EQGraph (VocalRackAudioProcessor& processor);

    void refresh(); // door de editor-timer aangeroepen

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    static juce::Colour bandColour (int band);

private:
    struct BandParams
    {
        juce::RangedAudioParameter* on = nullptr;
        juce::RangedAudioParameter* freq = nullptr;
        juce::RangedAudioParameter* gain = nullptr;
        juce::RangedAudioParameter* q = nullptr;
        juce::RangedAudioParameter* type = nullptr;
    };

    static constexpr float minFreq = 20.0f;
    static constexpr float maxFreq = 20000.0f;

    float freqToX (float freq) const;
    float xToFreq (float x) const;
    float gainToY (float db) const;
    float yToGain (float y) const;
    juce::Point<float> nodePosition (int band) const;
    int nodeAt (juce::Point<float> position) const;

    void rebuildCurves();
    void updateSpectrum();
    juce::Path buildSpectrumPath() const;
    void showBandMenu (int band);
    void resetBand (int band);
    void drawGrid (juce::Graphics&) const;
    void drawSoloShade (juce::Graphics&, int band) const;
    double sampleRateForDisplay() const;

    static void setParam (juce::RangedAudioParameter* param, float realValue);
    static void setParamWithGesture (juce::RangedAudioParameter* param, float realValue);
    static juce::String freqText (float hz);

    VocalRackAudioProcessor& audioProcessor;
    std::array<BandParams, VocalEQ::numBands> params;

    VocalEQ::Settings settings {};
    bool eqEnabled = true;
    double displaySampleRate = 0.0;

    juce::Rectangle<float> plot;
    juce::Path totalCurve, totalFill, selectedCurve;

    // Spectrum-analyzer
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder; // 2048
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::vector<float> incoming = std::vector<float> ((size_t) SpectrumFifo::capacity, 0.0f);
    std::vector<float> ring = std::vector<float> ((size_t) fftSize, 0.0f);
    std::vector<float> fftData = std::vector<float> ((size_t) fftSize * 2, 0.0f);
    std::vector<float> spectrumDb = std::vector<float> ((size_t) fftSize / 2, -120.0f);
    int ringPos = 0;
    int hovered = -1, selected = 2, dragging = -1;
    int soloBand = -1;                       // laatst bekende solo (voor het tekenen)
    bool soloHeld = false;                   // shift-slepen: tijdelijke solo
    int soloBeforeHold = -1;                 // terugzetten na het loslaten

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EQGraph)
};

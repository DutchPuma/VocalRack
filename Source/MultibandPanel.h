#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>
#include <vector>

#include "PluginProcessor.h"

// Multiband compressor-paneel, ingedeeld zoals Fruity Multiband Compressor:
//
//   [LIMITER]  [ bandgrafiek met sleepbare scheidingen ]  [ LOW BAND ] [ MID BAND ] [ HIGH BAND ]
//   [MIX/GAIN]  [ FROM TO | FROM TO | FROM TO ]           A M B, THRES RATIO KNEE / ATT REL GAIN + GR-meter

//==============================================================================
// Knop met waarde en onderschrift (voor dit paneel)
class PanelKnob : public juce::Component
{
public:
    PanelKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
               const juce::String& caption, juce::Colour colour, bool hardwareStyle);

    void resized() override;

private:
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelKnob)
};

//==============================================================================
// Grafiek: de drie banden als trapezium (zakt mee met de gain reduction).
// Elke band heeft een eigen begin en eind, allebei te verslepen:
//   - het eind (To) pak je in de bovenste helft, het begin (From) in de onderste helft
//   - Shift + slepen: randen die op dezelfde plek liggen bewegen samen (als één scheiding)
// Banden mogen elkaar raken, overlappen of een gat laten.
class MultibandGraph : public juce::Component
{
public:
    explicit MultibandGraph (VocalRackAudioProcessor& processor);

    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    static juce::Colour bandColour (int band);

private:
    // Rand-index: band * 2 + 0 = begin (From), band * 2 + 1 = eind (To)
    static constexpr int numEdges = 6;
    static int bandOf (int edge) { return edge / 2; }
    static bool isEnd (int edge) { return (edge % 2) == 1; }

    float freqToX (float freq) const;
    float xToFreq (float x) const;
    int edgeAt (juce::Point<float> position) const;

    VocalRackAudioProcessor& audioProcessor;
    std::array<juce::RangedAudioParameter*, numEdges> edgeParams {};
    std::array<float, numEdges> edges { 20.0f, 250.0f, 250.0f, 3000.0f, 3000.0f, 20000.0f };
    std::array<float, 3> shownGr {};
    std::array<int, 3> modes {};
    bool enabled = true;

    juce::Rectangle<float> plot;
    int hovered = -1;
    std::vector<int> dragging; // de rand(en) die nu versleept worden

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultibandGraph)
};

//==============================================================================
// Eén bandpaneel: titel, A/M/B-knoppen, 6 knoppen en een gain reduction-meter
class BandPanel : public juce::Component
{
public:
    BandPanel (VocalRackAudioProcessor& processor, int band);

    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void setMode (int newMode);

    VocalRackAudioProcessor& audioProcessor;
    const int band;
    int mode = 0;
    float shownGr = 0.0f;

    std::array<juce::TextButton, 3> modeButtons;
    std::unique_ptr<juce::ParameterAttachment> modeAttachment;
    std::array<std::unique_ptr<PanelKnob>, 6> knobs;

    juce::Rectangle<int> titleArea, meterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BandPanel)
};

//==============================================================================
class MultibandPanel : public juce::Component
{
public:
    explicit MultibandPanel (VocalRackAudioProcessor& processor);

    void refresh(); // ~30x per seconde vanuit de editor
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::ToggleButton limiterButton;
    juce::Label limiterLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> limiterAttachment;
    PanelKnob mixKnob, gainKnob;

    MultibandGraph graph;
    std::array<std::unique_ptr<PanelKnob>, 6> edgeKnobs; // per band: FROM en TO
    std::array<std::unique_ptr<BandPanel>, 3> bands;

    juce::Rectangle<int> leftArea, graphBlock, knobRow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MultibandPanel)
};

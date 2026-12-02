#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>

#include "EQSolo.h"

// EQ als channel strip met gekleurde hardware-knoppen, net als een SSL-achtige EQ:
//
//   HP/LP  |  LF  |  LMF  |  MF  |  HMF  |  HF  |  I/O
//
// Bovenste rij: gain (dB). Onderste rij: frequentie en Q. Onderaan: aan/uit per band.
// Elke knop hoort bij een bolletje in de grafiek (zelfde kleur), dus beide werken samen.
class EQStrip : public juce::Component
{
public:
    explicit EQStrip (juce::AudioProcessorValueTreeState& apvts);

    // Solo-knopjes koppelen aan de processor (door de editor) en bijwerken (~30x per seconde)
    void setSoloLink (std::function<int()> get, std::function<void (int)> set);
    void refresh();

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Group
    {
        juce::String name;
        juce::Colour colour;
        int columns = 2;
        juce::Rectangle<int> area;
    };

    struct Knob
    {
        juce::Slider slider;
        juce::Label caption;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        int group = 0, row = 0;
        float column = 0.0f; // 0.5 = midden tussen twee kolommen
    };

    struct Switch
    {
        juce::ToggleButton button;
        juce::Label caption;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
        juce::TextButton solo; // "S" (alleen bij banden)
        int group = 0;
        int soloBand = -1;
    };

    void addGroup (const juce::String& name, juce::Colour colour, int columns);
    void addKnob (int group, int row, float column, const juce::String& paramId, const juce::String& caption);
    void addSwitch (int group, const juce::String& paramId, const juce::String& caption, int soloBand = -1);

    juce::AudioProcessorValueTreeState& state;
    std::vector<Group> groups;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Switch>> switches;
    EQSoloLink soloLink;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EQStrip)
};

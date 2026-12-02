#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>
#include <vector>

#include "EQSolo.h"

// EQ met schuifbalken, zoals Parametric EQ 2:
// per band een verticale gain-fader in de kleur van het bolletje,
// daaronder een knop voor de frequentie en een voor de breedte (Q), en aan/uit.
// Bovenaan per band een keuzemenu voor het filtertype. Bij types zonder gain
// (cut, notch, band pass) wordt de fader grijs. Rechts een I/O-kolom met Input- en Output-fader en IN (EQ aan/uit).
class EQFaders : public juce::Component
{
public:
    explicit EQFaders (juce::AudioProcessorValueTreeState& apvts);

    void refresh(); // ~30x per seconde: fader grijs maken bij types zonder gain, solo-knopjes bijwerken

    // Solo-knopjes koppelen aan de processor (door de editor)
    void setSoloLink (std::function<int()> get, std::function<void (int)> set);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Control
    {
        juce::Slider slider;
        juce::Label caption;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Column
    {
        juce::String name;
        juce::Colour colour;
        int band = -1; // -1 = I/O-kolom
        bool isIO = false;

        std::unique_ptr<Control> fader, fader2, freq, q; // fader2 = output (alleen I/O)
        juce::ToggleButton onButton;
        juce::TextButton soloButton; // "S" (niet bij I/O)
        juce::Label onLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAttachment;
        juce::ComboBox typeBox;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> typeAttachment;

        juce::Rectangle<int> area;
    };

    std::unique_ptr<Control> makeFader (const juce::String& paramId, juce::Colour colour, const juce::String& caption);
    std::unique_ptr<Control> makeKnob (const juce::String& paramId, juce::Colour colour, const juce::String& caption);
    void setupSwitch (Column& column, const juce::String& paramId, const juce::String& caption);

    juce::AudioProcessorValueTreeState& state;
    std::vector<std::unique_ptr<Column>> columns;
    EQSoloLink soloLink;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EQFaders)
};

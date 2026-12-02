#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

#include "LookAndFeel.h"

// Koppeling tussen de S-knopjes (in KNOBS en FADERS) en de processor.
// De editor vult get/set in; zo hoeven EQStrip en EQFaders de processor niet te kennen.
struct EQSoloLink
{
    std::function<int()> get;        // welke band staat solo (-1 = geen)
    std::function<void (int)> set;

    int current() const { return get ? get() : -1; }

    void toggle (int band)
    {
        if (set)
            set (current() == band ? -1 : band);
    }
};

// "S"-knopje voor één band: klik = solo aan, nog eens klikken (of een andere band) = uit
inline void setupSoloButton (juce::TextButton& button, int band, juce::Colour colour, EQSoloLink& link)
{
    button.setButtonText ("S");
    button.setClickingTogglesState (false);
    button.setTooltip ("Solo: hoor alleen band " + juce::String (band + 1) + " (nog eens klikken = uit)");
    button.setColour (juce::TextButton::buttonColourId, RackColours::track);
    button.setColour (juce::TextButton::buttonOnColourId, colour);
    button.setColour (juce::TextButton::textColourOffId, RackColours::textDim);
    button.setColour (juce::TextButton::textColourOnId, colour.getPerceivedBrightness() > 0.6f ? juce::Colour (0xff0b0b0c)
                                                                                                : juce::Colours::white);
    button.onClick = [&link, &button, band]
    {
        link.toggle (band);
        button.setToggleState (link.current() == band, juce::dontSendNotification);
    };
}

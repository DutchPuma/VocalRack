#include "EQStrip.h"
#include "Parameters.h"
#include "LookAndFeel.h"

namespace
{
    constexpr int headerHeight = 22;
    constexpr int switchHeight = 26;
    constexpr int captionHeight = 14;
}

EQStrip::EQStrip (juce::AudioProcessorValueTreeState& apvts)
    : state (apvts)
{
    using namespace ParamIDs;

    // Band-nummers: 0 Low Cut, 1 Low Shelf, 2 Bell 1, 3 Bell 2, 4 Bell 3, 5 High Shelf, 6 High Cut
    addGroup ("HP / LP", RackColours::eqBand (0), 2);
    addKnob (0, 0, 0.0f, eqBand (6, sFreq), "LP Hz");
    addKnob (0, 0, 1.0f, eqBand (6, sQ),    "LP Q");
    addKnob (0, 1, 0.0f, eqBand (0, sFreq), "HP Hz");
    addKnob (0, 1, 1.0f, eqBand (0, sQ),    "HP Q");
    addSwitch (0, eqBand (0, sOn), "HP", 0);
    addSwitch (0, eqBand (6, sOn), "LP", 6);

    addGroup ("LF", RackColours::eqBand (1), 2);
    addKnob (1, 0, 0.5f, eqBand (1, sGain), "dB");
    addKnob (1, 1, 0.0f, eqBand (1, sFreq), "Hz");
    addKnob (1, 1, 1.0f, eqBand (1, sQ),    "Q");
    addSwitch (1, eqBand (1, sOn), "ON", 1);

    const char* bellNames[3] { "LMF", "MF", "HMF" };
    for (int i = 0; i < 3; ++i)
    {
        const int g = 2 + i;    // groep 2, 3, 4
        const int band = 2 + i; // Bell 1, 2, 3
        addGroup (bellNames[i], RackColours::eqBand (band), 2);
        addKnob (g, 0, 0.5f, eqBand (band, sGain), "dB");
        addKnob (g, 1, 0.0f, eqBand (band, sQ),    "Q");
        addKnob (g, 1, 1.0f, eqBand (band, sFreq), "Hz");
        addSwitch (g, eqBand (band, sOn), "ON", band);
    }

    addGroup ("HF", RackColours::eqBand (5), 2);
    addKnob (5, 0, 0.5f, eqBand (5, sGain), "dB");
    addKnob (5, 1, 0.0f, eqBand (5, sFreq), "Hz");
    addKnob (5, 1, 1.0f, eqBand (5, sQ),    "Q");
    addSwitch (5, eqBand (5, sOn), "ON", 5);

    addGroup ("I / O", RackColours::io, 1);
    addKnob (6, 0, 0.0f, inGain,  "INPUT");
    addKnob (6, 1, 0.0f, outGain, "OUTPUT");
    addSwitch (6, eqOn, "IN"); // EQ aan/uit, zoals de IN-knop op een hardware-EQ
}

void EQStrip::addGroup (const juce::String& name, juce::Colour colour, int columns)
{
    groups.push_back ({ name, colour, columns, {} });
}

void EQStrip::addKnob (int group, int row, float column, const juce::String& paramId, const juce::String& captionText)
{
    auto k = std::make_unique<Knob>();
    k->group = group;
    k->row = row;
    k->column = column;

    auto& s = k->slider;
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 15);
    s.setColour (juce::Slider::rotarySliderFillColourId, groups[(size_t) group].colour);
    s.getProperties().set ("hardware", true);
    addAndMakeVisible (s);
    k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, s);

    if (auto* p = state.getParameter (paramId))
    {
        s.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        s.setTooltip (p->getName (64));
    }

    k->caption.setText (captionText, juce::dontSendNotification);
    k->caption.setJustificationType (juce::Justification::centred);
    k->caption.setFont (k->caption.getFont().withHeight (11.0f));
    k->caption.setColour (juce::Label::textColourId, RackColours::textDim);
    k->caption.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k->caption);

    knobs.push_back (std::move (k));
}

void EQStrip::addSwitch (int group, const juce::String& paramId, const juce::String& captionText, int soloBand)
{
    auto sw = std::make_unique<Switch>();
    sw->group = group;
    sw->soloBand = soloBand;

    if (soloBand >= 0)
    {
        setupSoloButton (sw->solo, soloBand, RackColours::eqBand (soloBand), soloLink);
        addAndMakeVisible (sw->solo);
    }

    sw->button.setColour (juce::ToggleButton::tickColourId, groups[(size_t) group].colour);
    addAndMakeVisible (sw->button);
    sw->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, paramId, sw->button);

    sw->caption.setText (captionText, juce::dontSendNotification);
    sw->caption.setJustificationType (juce::Justification::centredRight);
    sw->caption.setFont (sw->caption.getFont().withHeight (11.0f).boldened());
    sw->caption.setColour (juce::Label::textColourId, RackColours::textDim);
    sw->caption.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (sw->caption);

    switches.push_back (std::move (sw));
}

void EQStrip::setSoloLink (std::function<int()> get, std::function<void (int)> set)
{
    soloLink.get = std::move (get);
    soloLink.set = std::move (set);
    refresh();
}

void EQStrip::refresh()
{
    const int soloed = soloLink.current();
    for (auto& sw : switches)
        if (sw->soloBand >= 0)
            sw->solo.setToggleState (sw->soloBand == soloed, juce::dontSendNotification);
}

void EQStrip::paint (juce::Graphics& g)
{
    // Frontplaat
    auto bounds = getLocalBounds().toFloat();
    g.setColour (RackColours::faceplate);
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

    g.setFont (g.getCurrentFont().withHeight (11.0f).boldened());

    for (size_t i = 0; i < groups.size(); ++i)
    {
        const auto& grp = groups[i];

        // Naam-labeltje bovenaan de groep
        auto label = grp.area.withHeight (headerHeight).reduced (6, 3)
                         .withSizeKeepingCentre (juce::jmin (grp.area.getWidth() - 8, 64), headerHeight - 6);
        g.setColour (grp.colour.withAlpha (0.18f));
        g.fillRoundedRectangle (label.toFloat(), 3.0f);
        g.setColour (grp.colour);
        g.drawText (grp.name, label, juce::Justification::centred);

        // Scheidingslijn met een knik, zoals op een hardware-EQ
        if (i > 0)
        {
            const float x = (float) grp.area.getX();
            const float top = (float) grp.area.getY() + 4.0f;
            const float bottom = (float) grp.area.getBottom() - 4.0f;
            const float midY = (float) grp.area.getCentreY();
            const float jog = (i % 2 == 0) ? 7.0f : -7.0f;

            juce::Path line;
            line.startNewSubPath (x + jog, top);
            line.lineTo (x + jog, midY - 14.0f);
            line.lineTo (x - jog, midY + 14.0f);
            line.lineTo (x - jog, bottom);

            g.setColour (RackColours::textDim.withAlpha (0.45f));
            g.strokePath (line, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
}

void EQStrip::resized()
{
    auto r = getLocalBounds().reduced (4, 2);

    int totalColumns = 0;
    for (auto& grp : groups)
        totalColumns += grp.columns;

    if (totalColumns == 0)
        return;

    const float colWidth = (float) r.getWidth() / (float) totalColumns;
    float x = (float) r.getX();

    for (auto& grp : groups)
    {
        const float w = colWidth * (float) grp.columns;
        grp.area = juce::Rectangle<int> (juce::roundToInt (x), r.getY(), juce::roundToInt (w), r.getHeight());
        x += w;
    }

    // Knoppen: 2 rijen tussen de kop en de schakelaars
    for (auto& k : knobs)
    {
        const auto& grp = groups[(size_t) k->group];
        auto inner = grp.area.withTrimmedTop (headerHeight).withTrimmedBottom (switchHeight);
        const int rowH = inner.getHeight() / 2;
        const int cellW = grp.area.getWidth() / grp.columns;

        auto cell = juce::Rectangle<int> (grp.area.getX() + juce::roundToInt (k->column * (float) cellW),
                                          inner.getY() + k->row * rowH, cellW, rowH).reduced (2, 2);

        k->caption.setBounds (cell.removeFromTop (captionHeight));
        k->slider.setBounds (cell);
    }

    // Schakelaars onderaan de groep (naast elkaar als er meerdere zijn)
    for (auto& grp : groups)
    {
        std::vector<Switch*> inGroup;
        for (auto& sw : switches)
            if (&groups[(size_t) sw->group] == &grp)
                inGroup.push_back (sw.get());

        if (inGroup.empty())
            continue;

        auto row = grp.area.withTrimmedTop (grp.area.getHeight() - switchHeight).reduced (2, 2);
        const int w = row.getWidth() / (int) inGroup.size();

        for (auto* sw : inGroup)
        {
            auto cell = row.removeFromLeft (w);
            if (sw->soloBand >= 0)
            {
                // S-knopje links in het vakje
                sw->solo.setBounds (cell.removeFromLeft (20).withSizeKeepingCentre (20, 18));
                cell.removeFromLeft (2);
            }
            auto pill = cell.removeFromRight (juce::jmin (40, cell.getWidth() / 2));
            sw->caption.setBounds (cell);
            sw->button.setBounds (pill);
        }
    }
}

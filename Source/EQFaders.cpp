#include "EQFaders.h"
#include "Parameters.h"
#include "LookAndFeel.h"

namespace
{
    constexpr int headerHeight = 20;
    constexpr int switchHeight = 24;
    constexpr int knobRowHeight = 70;
    constexpr int captionHeight = 13;
    constexpr int typeBoxHeight = 20;
}

EQFaders::EQFaders (juce::AudioProcessorValueTreeState& apvts)
    : state (apvts)
{
    using namespace ParamIDs;

    for (int b = 0; b < eqNumBands; ++b)
    {
        auto col = std::make_unique<Column>();
        col->name = "BAND " + juce::String (b + 1);
        col->colour = RackColours::eqBand (b);
        col->band = b;

        // Filtertype-keuze bovenaan de kolom
        col->typeBox.addItemList (eqTypeNames, 1);
        col->typeBox.setJustificationType (juce::Justification::centred);
        col->typeBox.setColour (juce::ComboBox::textColourId, col->colour);
        col->typeBox.setTooltip ("Filtertype van band " + juce::String (b + 1));
        addAndMakeVisible (col->typeBox);
        col->typeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, eqBand (b, sType), col->typeBox);

        col->fader = makeFader (eqBand (b, sGain), col->colour, "GAIN");
        col->freq  = makeKnob (eqBand (b, sFreq), col->colour, "FREQ");
        col->q     = makeKnob (eqBand (b, sQ),    col->colour, "Q");

        setupSwitch (*col, eqBand (b, sOn), "ON");
        setupSoloButton (col->soloButton, b, col->colour, soloLink);
        addAndMakeVisible (col->soloButton);
        columns.push_back (std::move (col));
    }

    // I/O-kolom
    auto io = std::make_unique<Column>();
    io->name = "I / O";
    io->colour = RackColours::io;
    io->isIO = true;
    io->fader  = makeFader (inGain,  io->colour, "IN");
    io->fader2 = makeFader (outGain, io->colour, "OUT");
    setupSwitch (*io, eqOn, "EQ");
    columns.push_back (std::move (io));
}

std::unique_ptr<EQFaders::Control> EQFaders::makeFader (const juce::String& paramId, juce::Colour colour, const juce::String& captionText)
{
    auto c = std::make_unique<Control>();
    auto& s = c->slider;
    s.setSliderStyle (juce::Slider::LinearVertical);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 15);
    s.setColour (juce::Slider::trackColourId, colour);
    s.getProperties().set ("fader", true);
    addAndMakeVisible (s);
    c->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, s);

    if (auto* p = state.getParameter (paramId))
    {
        s.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        s.setTooltip (p->getName (64));
    }

    c->caption.setText (captionText, juce::dontSendNotification);
    c->caption.setJustificationType (juce::Justification::centred);
    c->caption.setFont (c->caption.getFont().withHeight (10.5f));
    c->caption.setColour (juce::Label::textColourId, RackColours::textDim);
    c->caption.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (c->caption);
    return c;
}

std::unique_ptr<EQFaders::Control> EQFaders::makeKnob (const juce::String& paramId, juce::Colour colour, const juce::String& captionText)
{
    auto c = std::make_unique<Control>();
    auto& s = c->slider;
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 14);
    s.setColour (juce::Slider::rotarySliderFillColourId, colour);
    s.getProperties().set ("hardware", true);
    addAndMakeVisible (s);
    c->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, s);

    if (auto* p = state.getParameter (paramId))
    {
        s.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        s.setTooltip (p->getName (64));
    }

    c->caption.setText (captionText, juce::dontSendNotification);
    c->caption.setJustificationType (juce::Justification::centred);
    c->caption.setFont (c->caption.getFont().withHeight (10.5f));
    c->caption.setColour (juce::Label::textColourId, RackColours::textDim);
    c->caption.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (c->caption);
    return c;
}

void EQFaders::setupSwitch (Column& column, const juce::String& paramId, const juce::String& captionText)
{
    column.onButton.setColour (juce::ToggleButton::tickColourId, column.colour);
    addAndMakeVisible (column.onButton);
    column.onAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, paramId, column.onButton);

    column.onLabel.setText (captionText, juce::dontSendNotification);
    column.onLabel.setJustificationType (juce::Justification::centredRight);
    column.onLabel.setFont (column.onLabel.getFont().withHeight (10.5f).boldened());
    column.onLabel.setColour (juce::Label::textColourId, RackColours::textDim);
    column.onLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (column.onLabel);
}

void EQFaders::setSoloLink (std::function<int()> get, std::function<void (int)> set)
{
    soloLink.get = std::move (get);
    soloLink.set = std::move (set);
    refresh();
}

void EQFaders::refresh()
{
    const int soloed = soloLink.current();

    for (auto& col : columns)
    {
        if (col->band < 0 || col->fader == nullptr)
            continue;

        col->soloButton.setToggleState (col->band == soloed, juce::dontSendNotification);

        const int typeIndex = juce::roundToInt (state.getRawParameterValue (ParamIDs::eqBand (col->band, ParamIDs::sType))->load());
        const bool hasGain = typeIndex == 1 || typeIndex == 2 || typeIndex == 5; // Low Shelf, Bell, High Shelf

        if (col->fader->slider.isEnabled() != hasGain)
        {
            col->fader->slider.setEnabled (hasGain);
            col->fader->slider.setAlpha (hasGain ? 1.0f : 0.35f);
            col->fader->caption.setAlpha (hasGain ? 1.0f : 0.35f);
        }
    }
}

void EQFaders::paint (juce::Graphics& g)
{
    g.setColour (RackColours::faceplate);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);

    g.setFont (g.getCurrentFont().withHeight (10.5f).boldened());

    for (size_t i = 0; i < columns.size(); ++i)
    {
        const auto& col = *columns[i];

        // Gekleurde kop per kolom
        auto head = col.area.withHeight (headerHeight).reduced (3, 2);
        g.setColour (col.colour.withAlpha (0.18f));
        g.fillRoundedRectangle (head.toFloat(), 3.0f);
        g.setColour (col.colour);
        g.drawText (col.name, head, juce::Justification::centred);

        // Dunne scheiding tussen kolommen
        if (i > 0)
        {
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            g.drawVerticalLine (col.area.getX(), (float) col.area.getY() + 4.0f, (float) col.area.getBottom() - 4.0f);
        }
    }
}

void EQFaders::resized()
{
    auto r = getLocalBounds().reduced (4, 4);
    if (columns.empty())
        return;

    // I/O-kolom iets breder (twee faders naast elkaar)
    const float units = (float) (columns.size() - 1) + 1.4f;
    const float unitW = (float) r.getWidth() / units;
    float x = (float) r.getX();

    auto placeControl = [] (Control& c, juce::Rectangle<int> area)
    {
        c.caption.setBounds (area.removeFromTop (captionHeight));
        c.slider.setBounds (area);
    };

    for (auto& colPtr : columns)
    {
        auto& col = *colPtr;
        const float w = col.isIO ? unitW * 1.4f : unitW;
        col.area = juce::Rectangle<int> (juce::roundToInt (x), r.getY(), juce::roundToInt (w), r.getHeight());
        x += w;

        auto a = col.area.reduced (3, 0);
        a.removeFromTop (headerHeight + 2);

        // Aan/uit onderaan
        auto sw = a.removeFromBottom (switchHeight);
        if (! col.isIO)
        {
            col.soloButton.setBounds (sw.removeFromLeft (22).withSizeKeepingCentre (22, 18));
            sw.removeFromLeft (2);
        }
        auto pill = sw.removeFromRight (juce::jmin (40, sw.getWidth() / 2));
        col.onLabel.setBounds (sw);
        col.onButton.setBounds (pill);

        if (col.isIO)
        {
            const int half = a.getWidth() / 2;
            placeControl (*col.fader, a.removeFromLeft (half));
            placeControl (*col.fader2, a);
        }
        else
        {
            // Type-menu, fader, en FREQ en Q naast elkaar onder
            col.typeBox.setBounds (a.removeFromTop (typeBoxHeight).reduced (1, 0));
            a.removeFromTop (2);
            auto knobs = a.removeFromBottom (knobRowHeight);
            placeControl (*col.fader, a);
            const int half = knobs.getWidth() / 2;
            placeControl (*col.freq, knobs.removeFromLeft (half));
            placeControl (*col.q, knobs);
        }
    }
}

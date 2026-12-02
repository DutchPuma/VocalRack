#include "PluginEditor.h"
#include "Presets.h"

#include <cmath>
#include <iterator>

//==============================================================================
// ParamControl
//==============================================================================
ParamControl::ParamControl (APVTS& apvts, const juce::String& paramId, juce::Colour accent)
{
    auto* param = apvts.getParameter (paramId);
    jassert (param != nullptr); // verkeerde parameter-ID?

    label.setText (param->getName (32), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (label.getFont().withHeight (12.5f));
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
    {
        kind = Kind::combo;
        combo.addItemList (choice->choices, 1);
        combo.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (combo);
        comboAttachment = std::make_unique<APVTS::ComboBoxAttachment> (apvts, paramId, combo);
    }
    else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
    {
        kind = Kind::toggle;
        toggle.setColour (juce::ToggleButton::tickColourId, accent);
        addAndMakeVisible (toggle);
        buttonAttachment = std::make_unique<APVTS::ButtonAttachment> (apvts, paramId, toggle);
    }
    else
    {
        kind = Kind::knob;
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        addAndMakeVisible (slider);
        sliderAttachment = std::make_unique<APVTS::SliderAttachment> (apvts, paramId, slider);

        // Dubbelklik = terug naar standaardwaarde
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    }
}

void ParamControl::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));

    switch (kind)
    {
        case Kind::combo:  combo.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 6, 110), 24)); break;
        case Kind::toggle: toggle.setBounds (r.withSizeKeepingCentre (r.getWidth(), 26)); break;
        case Kind::knob:
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmin (80, r.getWidth()), 18);
            slider.setBounds (r);
            break;
    }
}

//==============================================================================
// Section
//==============================================================================
Section::Section (APVTS& apvts, const juce::String& titleText, const juce::String& bypassId,
                  const juce::StringArray& paramIds, int numColumns, juce::Colour accentColour)
    : title (titleText), accent (accentColour), columns (juce::jmax (1, numColumns))
{
    hasBypass = bypassId.isNotEmpty();
    if (hasBypass)
    {
        bypass.setColour (juce::ToggleButton::tickColourId, accent);
        bypass.setTooltip ("Aan / uit");
        addAndMakeVisible (bypass);
        bypassAttachment = std::make_unique<APVTS::ButtonAttachment> (apvts, bypassId, bypass);
    }

    for (auto& id : paramIds)
    {
        if (id.isEmpty())
        {
            controls.push_back (nullptr); // leeg vakje
            continue;
        }

        auto c = std::make_unique<ParamControl> (apvts, id, accent);
        addAndMakeVisible (*c);
        controls.push_back (std::move (c));
    }
}

void Section::addMeter (const juce::String& name, std::function<float()> getGainReductionDb)
{
    meters.push_back ({ name, std::move (getGainReductionDb), 0.0f });
    resized();
}

void Section::setContent (juce::Component& component, bool dimWhenOff)
{
    content = &component;
    dimContent = dimWhenOff;
    addAndMakeVisible (component);
    resized();
}

void Section::refresh()
{
    const bool on = ! hasBypass || bypass.getToggleState();
    for (auto& c : controls)
        if (c != nullptr)
            c->setAlpha (on ? 1.0f : 0.35f);

    if (content != nullptr && dimContent)
        content->setAlpha (on ? 1.0f : 0.45f);

    if (meters.empty())
        return;

    for (auto& m : meters)
    {
        const float target = on ? m.get() : 0.0f;
        // Snel omhoog, rustig terugvallen
        m.shown = target > m.shown ? target : m.shown * 0.85f + target * 0.15f;
    }

    repaint (meterArea);
}

void Section::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (RackColours::panel);
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (RackColours::panelEdge);
    g.drawRoundedRectangle (bounds, 10.0f, 1.0f);

    // Titel met gekleurd streepje
    auto t = titleArea;
    g.setColour (accent);
    g.fillRoundedRectangle (t.removeFromLeft (4).toFloat().reduced (0.0f, 5.0f), 2.0f);
    t.removeFromLeft (8);
    g.setColour (RackColours::text);
    g.setFont (g.getCurrentFont().withHeight (15.0f).boldened());
    g.drawText (title.toUpperCase(), t, juce::Justification::centredLeft);

    // Gain reduction meters (0 tot 24 dB, groeien van boven naar beneden)
    if (! meters.empty())
    {
        const float maxDb = 24.0f;
        const int meterW = meterArea.getWidth() / (int) meters.size();
        g.setFont (g.getCurrentFont().withHeight (10.5f));

        for (size_t i = 0; i < meters.size(); ++i)
        {
            auto col = juce::Rectangle<int> (meterArea.getX() + (int) i * meterW, meterArea.getY(), meterW, meterArea.getHeight()).reduced (4, 0);
            auto nameArea = col.removeFromBottom (14);
            auto valueArea = col.removeFromTop (14);
            auto bar = col.reduced (2, 2).toFloat();

            g.setColour (RackColours::track);
            g.fillRoundedRectangle (bar, 3.0f);

            const float frac = juce::jlimit (0.0f, 1.0f, meters[i].shown / maxDb);
            g.setColour (RackColours::meter);
            g.fillRoundedRectangle (bar.withHeight (bar.getHeight() * frac), 3.0f);

            g.setColour (RackColours::textDim);
            g.drawText (meters[i].name, nameArea, juce::Justification::centred);
            g.drawText (juce::String (meters[i].shown, 1), valueArea, juce::Justification::centred);
        }
    }
}

void Section::resized()
{
    auto r = getLocalBounds().reduced (10, 8);

    titleArea = r.removeFromTop (26);
    if (hasBypass)
        bypass.setBounds (titleArea.removeFromRight (46));

    r.removeFromTop (4);

    if (! meters.empty())
    {
        meterArea = r.removeFromRight ((int) meters.size() * 30 + 4);
        r.removeFromRight (6);
    }

    if (content != nullptr)
        content->setBounds (r);

    if (controls.empty())
        return;

    const int numCells = (int) controls.size();
    const int rows = (numCells + columns - 1) / columns;
    const int cellW = r.getWidth() / columns;
    const int cellH = r.getHeight() / rows;

    for (int i = 0; i < numCells; ++i)
    {
        if (controls[(size_t) i] == nullptr)
            continue;

        const int col = i % columns;
        const int row = i / columns;
        controls[(size_t) i]->setBounds (juce::Rectangle<int> (r.getX() + col * cellW, r.getY() + row * cellH, cellW, cellH).reduced (3));
    }
}

//==============================================================================
// Editor
//==============================================================================
namespace
{
    const int sizeChoices[] { 60, 70, 80, 90, 100, 115, 130, 150 }; // procenten
    const juce::Identifier uiScaleId { "uiScale" };
}

VocalRackAudioProcessorEditor::VocalRackAudioProcessorEditor (VocalRackAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      eqGraph (p),
      eqStrip (p.apvts),
      eqFaders (p.apvts),
      eqPanel (p.apvts, eqGraph, eqStrip, eqFaders),
      multibandPanel (p),
      gateSection (p.apvts, "Gate", ParamIDs::gtOn,
                   { ParamIDs::gtThresh, ParamIDs::gtRange, ParamIDs::gtRelease, "" },
                   2, RackColours::gate),
      eqSection (p.apvts, "EQ", ParamIDs::eqOn, juce::StringArray(), 1, RackColours::eq),
      compSection (p.apvts, "Multiband Compressor", ParamIDs::mbOn, juce::StringArray(), 1, RackColours::comp),
      deEssSection (p.apvts, "De-Esser", ParamIDs::deOn,
                    { ParamIDs::deFreq, ParamIDs::deThresh, ParamIDs::deRange, ParamIDs::deListen },
                    2, RackColours::deEss),
      satSection (p.apvts, "Saturation", ParamIDs::satOn,
                  { ParamIDs::satType, ParamIDs::satDrive, ParamIDs::satTone,
                    ParamIDs::satMix, ParamIDs::satOut, "" },
                  3, RackColours::saturation),
      doublerSection (p.apvts, "Doubler", ParamIDs::dbOn,
                      { ParamIDs::dbAmount, ParamIDs::dbWidth, ParamIDs::dbDetune, "" },
                      2, RackColours::doubler),
      delaySection (p.apvts, "Delay", ParamIDs::dlOn,
                    { ParamIDs::dlTime, ParamIDs::dlDivision, ParamIDs::dlSync,
                      ParamIDs::dlPingPong, ParamIDs::dlFeedback, ParamIDs::dlHighCut,
                      ParamIDs::dlLevel, ParamIDs::dlDuck, "" },
                    3, RackColours::delay),
      reverbSection (p.apvts, "Reverb", ParamIDs::rvOn,
                     { ParamIDs::rvPreDelay, ParamIDs::rvSize, ParamIDs::rvDamping,
                       ParamIDs::rvWidth, ParamIDs::rvLowCut, ParamIDs::rvLevel,
                       ParamIDs::rvDuck, "", "" },
                     3, RackColours::reverb),
      levelMeters (p)
{
    setLookAndFeel (&lookAndFeel);

    eqSection.setContent (eqPanel);
    compSection.setContent (multibandPanel, true);
    deEssSection.addMeter ("GR", [this] { return audioProcessor.getDeEssReduction(); });
    gateSection.addMeter ("GR", [this] { return audioProcessor.getGateReduction(); });

    for (auto* s : { &gateSection, &eqSection, &compSection, &deEssSection, &satSection, &doublerSection, &delaySection, &reverbSection })
        canvas.addAndMakeVisible (s);

    // Presets
    presetBox.addItemList (Presets::names(), 1);
    presetBox.setTextWhenNothingSelected ("Preset...");
    presetBox.setTooltip ("Fabriekspresets: startpunten voor verschillende vocals");
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
        {
            audioProcessor.applyFactoryPreset (idx);
            // Naam laten staan, maar niets "geselecteerd": zo kun je dezelfde preset nog eens kiezen
            presetBox.setText ("Preset: " + Presets::names()[idx], juce::dontSendNotification);
        }
    };
    canvas.addAndMakeVisible (presetBox);

    // A/B-vergelijking
    for (int i = 0; i < 2; ++i)
    {
        auto& b = abButtons[(size_t) i];
        b.setButtonText (i == 0 ? "A" : "B");
        b.setTooltip ("Wissel tussen instelling A en B");
        b.setClickingTogglesState (false);
        b.setColour (juce::TextButton::buttonColourId, RackColours::track);
        b.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffffc93c));
        b.setColour (juce::TextButton::textColourOffId, RackColours::textDim);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
        b.setConnectedEdges (i == 0 ? juce::Button::ConnectedOnRight : juce::Button::ConnectedOnLeft);
        b.onClick = [this, i] { audioProcessor.switchABSlot (i); updateABButtons(); };
        canvas.addAndMakeVisible (b);
    }
    copyButton.setColour (juce::TextButton::buttonColourId, RackColours::track);
    copyButton.setColour (juce::TextButton::textColourOffId, RackColours::text);
    copyButton.onClick = [this] { audioProcessor.copyToOtherSlot(); };
    canvas.addAndMakeVisible (copyButton);
    updateABButtons();

    canvas.addAndMakeVisible (levelMeters);

    // Formaat-menu rechtsboven
    for (int i = 0; i < (int) std::size (sizeChoices); ++i)
        sizeBox.addItem ("Size " + juce::String (sizeChoices[i]) + "%", i + 1);
    sizeBox.setTooltip ("Grootte van het venster (je kunt ook de hoek rechtsonder slepen)");
    sizeBox.onChange = [this]
    {
        const int idx = sizeBox.getSelectedId() - 1;
        if (idx >= 0 && idx < (int) std::size (sizeChoices))
            setScale ((float) sizeChoices[idx] / 100.0f);
    };
    canvas.addAndMakeVisible (sizeBox);

    addAndMakeVisible (canvas);

    // Schaalbaar venster: hoek rechtsonder slepen, verhouding blijft gelijk
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (baseWidth * 0.5f), juce::roundToInt (baseHeight * 0.5f),
                     juce::roundToInt (baseWidth * 2.0f), juce::roundToInt (baseHeight * 2.0f));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);

    // Laatst gebruikte grootte terugzetten (wordt in het project opgeslagen)
    const float saved = (float) (double) audioProcessor.apvts.state.getProperty (uiScaleId, (double) defaultScale());
    setScale (juce::jlimit (0.5f, 2.0f, saved));

    startTimerHz (30);
}

VocalRackAudioProcessorEditor::~VocalRackAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

float VocalRackAudioProcessorEditor::defaultScale()
{
    // Zo groot mogelijk zonder groter te worden dan het scherm (max 100%)
    if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto area = display->userBounds;
        const float fit = juce::jmin (((float) area.getWidth() - 60.0f) / (float) baseWidth,
                                      ((float) area.getHeight() - 120.0f) / (float) baseHeight);
        return juce::jlimit (0.5f, 1.0f, fit);
    }
    return 0.8f;
}

void VocalRackAudioProcessorEditor::updateABButtons()
{
    const int slot = audioProcessor.getABSlot();
    for (int i = 0; i < 2; ++i)
        abButtons[(size_t) i].setToggleState (i == slot, juce::dontSendNotification);

    copyButton.setButtonText (slot == 0 ? "A > B" : "B > A");
    copyButton.setTooltip (slot == 0 ? "Kopieer A naar B" : "Kopieer B naar A");
}

void VocalRackAudioProcessorEditor::setScale (float scale)
{
    setSize (juce::roundToInt ((float) baseWidth * scale), juce::roundToInt ((float) baseHeight * scale));
}

void VocalRackAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (RackColours::background);
}

void VocalRackAudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseWidth;

    canvas.setBounds (0, 0, baseWidth, baseHeight);
    canvas.setTransform (juce::AffineTransform::scale (scale));

    // Grootte onthouden en het menu laten kloppen
    audioProcessor.apvts.state.setProperty (uiScaleId, (double) scale, nullptr);

    int closest = 0;
    for (int i = 1; i < (int) std::size (sizeChoices); ++i)
        if (std::abs ((float) sizeChoices[i] / 100.0f - scale) < std::abs ((float) sizeChoices[closest] / 100.0f - scale))
            closest = i;

    const bool exact = std::abs ((float) sizeChoices[closest] / 100.0f - scale) < 0.005f;
    if (exact)
        sizeBox.setSelectedId (closest + 1, juce::dontSendNotification);
    else
        sizeBox.setText (juce::String (juce::roundToInt (scale * 100.0f)) + "%", juce::dontSendNotification);
}

void VocalRackAudioProcessorEditor::paintCanvas (juce::Graphics& g)
{
    g.fillAll (RackColours::background);

    auto h = headerArea;
    g.setColour (RackColours::text);
    g.setFont (g.getCurrentFont().withHeight (24.0f).boldened());
    g.drawText ("VOCAL RACK", h.removeFromLeft (220), juce::Justification::centredLeft);

}

void VocalRackAudioProcessorEditor::layoutCanvas()
{
    auto r = canvas.getLocalBounds().reduced (12);
    headerArea = r.removeFromTop (40).reduced (6, 0);
    {
        // VOCAL RACK | Preset | A B kopie | meters | Size
        auto h = headerArea;
        h.removeFromLeft (200);
        presetBox.setBounds (h.removeFromLeft (220).withSizeKeepingCentre (220, 26));
        h.removeFromLeft (12);
        auto ab = h.removeFromLeft (130).withSizeKeepingCentre (130, 26);
        abButtons[0].setBounds (ab.removeFromLeft (32));
        abButtons[1].setBounds (ab.removeFromLeft (32));
        ab.removeFromLeft (6);
        copyButton.setBounds (ab);
        sizeBox.setBounds (h.removeFromRight (130).withSizeKeepingCentre (130, 26));
        h.removeFromRight (20);
        levelMeters.setBounds (h.removeFromRight (360).reduced (0, 4));
    }
    r.removeFromTop (4);

    const int total = r.getHeight();

    // Rij 1: EQ (grafiek + channel strip)
    eqSection.setBounds (r.removeFromTop (juce::roundToInt ((float) total * 0.34f)).reduced (5));

    // Rij 2: Multiband compressor over de volle breedte
    compSection.setBounds (r.removeFromTop (juce::roundToInt ((float) total * 0.30f)).reduced (5));

    // Rij 3: Gate | De-Esser | Saturation | Doubler | Delay | Reverb
    const int w = r.getWidth();
    gateSection.setBounds (r.removeFromLeft (juce::roundToInt ((float) w * 0.158f)).reduced (5));
    deEssSection.setBounds (r.removeFromLeft (juce::roundToInt ((float) w * 0.158f)).reduced (5));
    satSection.setBounds (r.removeFromLeft (juce::roundToInt ((float) w * 0.183f)).reduced (5));
    doublerSection.setBounds (r.removeFromLeft (juce::roundToInt ((float) w * 0.129f)).reduced (5));
    delaySection.setBounds (r.removeFromLeft (juce::roundToInt ((float) w * 0.183f)).reduced (5));
    reverbSection.setBounds (r.reduced (5));
}

void VocalRackAudioProcessorEditor::timerCallback()
{
    for (auto* s : { &gateSection, &eqSection, &compSection, &deEssSection, &satSection, &doublerSection, &delaySection, &reverbSection })
        s->refresh();

    levelMeters.refresh();

    // A/B kan ook van buitenaf veranderen (bijv. preset geladen): knoppen bijwerken
    if (abButtons[(size_t) audioProcessor.getABSlot()].getToggleState() == false)
        updateABButtons();

    eqGraph.refresh();
    eqFaders.refresh();
    multibandPanel.refresh();
}

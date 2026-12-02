#include "PluginEditor.h"
#include "Presets.h"
#include "PresetManager.h"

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

void Section::enablePresets (std::function<void (juce::Component&)> onClick)
{
    presetsButton.setButtonText ("PRESETS");
    presetsButton.setTooltip ("Presets voor " + title + ": kiezen, opslaan of laden");
    presetsButton.setColour (juce::TextButton::buttonColourId, RackColours::track);
    presetsButton.setColour (juce::TextButton::textColourOffId, RackColours::textDim);
    presetsButton.onClick = [this, onClick] { onClick (presetsButton); };
    addAndMakeVisible (presetsButton);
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

    if (on != lastOn)
    {
        lastOn = on;
        repaint();
    }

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
    const bool on = ! hasBypass || bypass.getToggleState();

    const float corner = 14.0f;

    // Paneel: getint in de eigen kleur, met een zachte kleurgloed van boven
    const auto base = RackColours::panel.interpolatedWith (accent, on ? 0.05f : 0.015f);
    g.setGradientFill (juce::ColourGradient (base.brighter (0.06f), 0.0f, bounds.getY(),
                                             base.darker (0.25f), 0.0f, bounds.getBottom(), false));
    g.fillRoundedRectangle (bounds, corner);

    {
        juce::Graphics::ScopedSaveState s (g);
        juce::Path clip;
        clip.addRoundedRectangle (bounds, corner);
        g.reduceClipRegion (clip);
        g.setGradientFill (juce::ColourGradient (accent.withAlpha (on ? 0.09f : 0.02f), bounds.getX() + 30.0f, bounds.getY(),
                                                 accent.withAlpha (0.0f), bounds.getX() + 30.0f, bounds.getY() + 90.0f, false));
        g.fillRect (bounds.withHeight (90.0f));
    }

    g.setColour (accent.withAlpha (on ? 0.4f : 0.12f));
    g.drawRoundedRectangle (bounds, corner, 1.2f);

    // Titel in een gekleurd snoep-labeltje
    {
        const auto font = RackColours::titleFont (13.0f).withExtraKerningFactor (0.05f);
        const auto txt = title.toUpperCase();
        const float textW = juce::GlyphArrangement::getStringWidth (font, txt);
        auto t = titleArea.toFloat();
        // Smal paneel? Dan wordt het labeltje (en de tekst) iets ingeknepen i.p.v. over de knoppen heen te lopen
        const auto chip = juce::Rectangle<float> (t.getX(), t.getCentreY() - 11.0f, juce::jmin (textW + 24.0f, t.getWidth()), 22.0f);

        if (on)
        {
            g.setColour (accent.withAlpha (0.3f));
            g.fillRoundedRectangle (chip.expanded (2.5f).translated (0.0f, 1.5f), 13.5f);
            g.setGradientFill (juce::ColourGradient (accent.brighter (0.35f), chip.getX(), chip.getY(),
                                                     accent.darker (0.1f), chip.getRight(), chip.getBottom(), false));
        }
        else
        {
            g.setColour (RackColours::track);
        }
        g.fillRoundedRectangle (chip, 11.0f);

        if (on)
        {
            g.setColour (juce::Colours::white.withAlpha (0.3f));
            g.fillRoundedRectangle (chip.reduced (8.0f, 3.0f).removeFromTop (3.0f), 1.5f);
        }

        // Witte tekst op rood, zwarte tekst op goud en wit
        const auto onText = accent.getPerceivedBrightness() > 0.6f ? juce::Colour (0xff0b0b0c) : juce::Colours::white;
        g.setColour (on ? onText : RackColours::textDim);
        g.setFont (font);
        g.drawFittedText (txt, chip.reduced (7.0f, 0.0f).translated (0.0f, 0.5f).getSmallestIntegerContainer(),
                          juce::Justification::centred, 1, 0.6f);
    }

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
            g.setGradientFill (juce::ColourGradient (RackColours::gold, 0.0f, bar.getY(),
                                                     RackColours::red, 0.0f, bar.getBottom(), false));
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

    if (presetsButton.isVisible())
    {
        // Smalle secties: compact knopje (•••), zodat de titel leesbaar blijft
        const bool wide = titleArea.getWidth() > 200;
        const int w = wide ? 74 : 30;
        presetsButton.setButtonText (wide ? juce::String ("PRESETS") : juce::String (juce::CharPointer_UTF8 ("\xe2\x80\xa2\xe2\x80\xa2\xe2\x80\xa2")));
        presetsButton.setBounds (titleArea.removeFromRight (w + 4).withSizeKeepingCentre (w, 20));
        titleArea.removeFromRight (6);
    }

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
      presetManager (p.apvts),
      levelMeters (p)
{
    setLookAndFeel (&lookAndFeel);

    eqSection.setContent (eqPanel);

    // Solo-knopjes (S) in KNOBS en FADERS praten met de processor
    eqStrip.setSoloLink ([this] { return audioProcessor.getEqSolo(); }, [this] (int band) { audioProcessor.setEqSolo (band); });
    eqFaders.setSoloLink ([this] { return audioProcessor.getEqSolo(); }, [this] (int band) { audioProcessor.setEqSolo (band); });
    compSection.setContent (multibandPanel, true);
    deEssSection.addMeter ("GR", [this] { return audioProcessor.getDeEssReduction(); });
    gateSection.addMeter ("GR", [this] { return audioProcessor.getGateReduction(); });

    for (auto* s : { &gateSection, &eqSection, &compSection, &deEssSection, &satSection, &doublerSection, &delaySection, &reverbSection })
        canvas.addAndMakeVisible (s);

    // Presets voor de hele rack (header)
    presetButton.setTooltip ("Presets voor de hele rack: kiezen, opslaan of laden");
    presetButton.setColour (juce::TextButton::buttonColourId, RackColours::track);
    presetButton.setColour (juce::TextButton::textColourOffId, RackColours::text);
    presetButton.onClick = [this] { showPresetMenu (PresetManager::fullRack(), presetButton); };
    canvas.addAndMakeVisible (presetButton);
    setPresetName (audioProcessor.apvts.state.getProperty ("presetName", "Init").toString());

    // Presets per module, via de PRESETS-knop in elke sectie
    auto hookUp = [this] (Section& section, const juce::String& prefix)
    {
        for (auto& m : PresetManager::modules())
            if (m.prefix == prefix)
            {
                const auto module = m;
                section.enablePresets ([this, module] (juce::Component& target) { showPresetMenu (module, target); });
            }
    };
    hookUp (gateSection, "gt");
    hookUp (eqSection, "eq");
    hookUp (deEssSection, "de");
    hookUp (compSection, "mb");
    hookUp (satSection, "sat");
    hookUp (doublerSection, "db");
    hookUp (delaySection, "dl");
    hookUp (reverbSection, "rv");

    // A/B-vergelijking
    for (int i = 0; i < 2; ++i)
    {
        auto& b = abButtons[(size_t) i];
        b.setButtonText (i == 0 ? "A" : "B");
        b.setTooltip ("Wissel tussen instelling A en B");
        b.setClickingTogglesState (false);
        b.setColour (juce::TextButton::buttonColourId, RackColours::track);
        b.setColour (juce::TextButton::buttonOnColourId, i == 0 ? RackColours::red : RackColours::gold); // A = rood, B = goud
        b.setColour (juce::TextButton::textColourOffId, RackColours::textDim);
        b.setColour (juce::TextButton::textColourOnId, i == 0 ? juce::Colours::white : juce::Colour (0xff0b0b0c));
        b.setConnectedEdges (i == 0 ? juce::Button::ConnectedOnRight : juce::Button::ConnectedOnLeft);
        b.onClick = [this, i] { audioProcessor.switchABSlot (i); updateABButtons(); };
        canvas.addAndMakeVisible (b);
    }
    copyButton.setColour (juce::TextButton::buttonColourId, RackColours::track);
    copyButton.setColour (juce::TextButton::textColourOffId, RackColours::text);
    copyButton.onClick = [this] { audioProcessor.copyToOtherSlot(); };
    canvas.addAndMakeVisible (copyButton);
    updateABButtons();

    // Phase flip: polariteit van de input omdraaien
    phaseButton.setButtonText (juce::String (juce::CharPointer_UTF8 ("\xc3\x98"))); // Ø
    phaseButton.setTooltip ("Phase flip: polariteit omdraaien (handig bij meerdere microfoons op dezelfde stem)");
    phaseButton.setClickingTogglesState (true);
    phaseButton.setColour (juce::TextButton::buttonColourId, RackColours::track);
    phaseButton.setColour (juce::TextButton::buttonOnColourId, RackColours::red);
    phaseButton.setColour (juce::TextButton::textColourOffId, RackColours::textDim);
    phaseButton.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    phaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, ParamIDs::phaseInv, phaseButton);
    canvas.addAndMakeVisible (phaseButton);

    // Auto-gain: output even luid als de input, zodat je eerlijk vergelijkt (harder klinkt altijd "beter")
    autoGainButton.setTooltip ("Auto gain: houdt de output even luid als wat er binnenkomt. "
                               "Zo hoor je of de rack het echt beter maakt, niet alleen harder.");
    autoGainButton.setClickingTogglesState (true);
    autoGainButton.setColour (juce::TextButton::buttonColourId, RackColours::track);
    autoGainButton.setColour (juce::TextButton::buttonOnColourId, RackColours::gold);
    autoGainButton.setColour (juce::TextButton::textColourOffId, RackColours::textDim);
    autoGainButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff0b0b0c));
    autoGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, ParamIDs::autoGain, autoGainButton);
    canvas.addAndMakeVisible (autoGainButton);
    updateAutoGainButton();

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
    // Nooit groter dan het scherm
    setScale (juce::jlimit (0.5f, juce::jmax (0.5f, screenFitScale()), saved));

    startTimerHz (30);
}

VocalRackAudioProcessorEditor::~VocalRackAudioProcessorEditor()
{
    stopTimer();
    audioProcessor.setEqSolo (-1); // venster dicht = solo uit, zodat je nooit per ongeluk alleen één band hoort
    setLookAndFeel (nullptr);
}

float VocalRackAudioProcessorEditor::screenFitScale()
{
    // Hoe groot het venster maximaal kan op het hoofdscherm
    if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto area = display->userBounds;
        return juce::jmin (((float) area.getWidth() - 60.0f) / (float) baseWidth,
                           ((float) area.getHeight() - 120.0f) / (float) baseHeight);
    }
    return 0.8f;
}

float VocalRackAudioProcessorEditor::defaultScale()
{
    // Zo groot mogelijk zonder groter te worden dan het scherm (max 100%)
    return juce::jlimit (0.5f, 1.0f, screenFitScale());
}

//==============================================================================
// Presets
//==============================================================================
void VocalRackAudioProcessorEditor::setPresetName (const juce::String& name)
{
    presetButton.setButtonText ("Preset: " + name + "  v");
    audioProcessor.apvts.state.setProperty ("presetName", name, nullptr);
}

void VocalRackAudioProcessorEditor::showPresetMenu (const PresetManager::Module& module, juce::Component& target)
{
    const bool full = module.prefix.isEmpty();
    const auto& factory = full ? Presets::factory() : Presets::moduleFactory (module.prefix);
    const auto userFiles = PresetManager::userPresets (module);

    enum { factoryBase = 1, userBase = 1000, saveId = 9000, loadId = 9001, folderId = 9002 };

    juce::PopupMenu menu;
    menu.addSectionHeader (full ? "Presets - hele rack" : "Presets - " + module.name);

    menu.addSectionHeader ("Fabriek");
    for (int i = 0; i < (int) factory.size(); ++i)
        menu.addItem (factoryBase + i, factory[(size_t) i].name);

    menu.addSectionHeader ("Mijn presets");
    if (userFiles.isEmpty())
        menu.addItem (-1, "(nog geen - gebruik 'Opslaan als...')", false);
    for (int i = 0; i < userFiles.size(); ++i)
        menu.addItem (userBase + i, userFiles[i].getFileNameWithoutExtension());

    menu.addSeparator();
    menu.addItem (saveId, "Opslaan als...");
    menu.addItem (loadId, "Laden uit bestand...");
    menu.addItem (folderId, "Presets-map openen");

    juce::Component::SafePointer<VocalRackAudioProcessorEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target),
                        [safe, module, full, userFiles] (int result)
                        {
                            if (safe == nullptr || result <= 0)
                                return;

                            auto& ed = *safe;

                            if (result >= factoryBase && result < userBase)
                            {
                                const auto& list = full ? Presets::factory() : Presets::moduleFactory (module.prefix);
                                const auto& preset = list[(size_t) (result - factoryBase)];
                                ed.presetManager.apply (module, preset.values);
                                if (full)
                                    ed.setPresetName (preset.name);
                            }
                            else if (result >= userBase && result < saveId)
                            {
                                const auto file = userFiles[result - userBase];
                                if (ed.presetManager.load (module, file) && full)
                                    ed.setPresetName (file.getFileNameWithoutExtension());
                            }
                            else if (result == saveId)
                            {
                                ed.savePresetAs (module);
                            }
                            else if (result == loadId)
                            {
                                ed.loadPresetFromFile (module);
                            }
                            else if (result == folderId)
                            {
                                auto folder = PresetManager::folderFor (module);
                                folder.createDirectory();
                                folder.revealToUser();
                            }
                        });
}

void VocalRackAudioProcessorEditor::savePresetAs (const PresetManager::Module& module)
{
    auto folder = PresetManager::folderFor (module);
    folder.createDirectory();

    const auto ext = PresetManager::extensionFor (module);
    fileChooser = std::make_unique<juce::FileChooser> ("Preset opslaan (" + module.name + ")",
                                                       folder.getChildFile ("Mijn preset" + ext), "*" + ext);

    juce::Component::SafePointer<VocalRackAudioProcessorEditor> safe (this);
    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [safe, module] (const juce::FileChooser& chooser)
                              {
                                  if (safe == nullptr)
                                      return;

                                  auto file = chooser.getResult();
                                  if (file == juce::File())
                                      return;

                                  if (safe->presetManager.save (module, file) && module.prefix.isEmpty())
                                      safe->setPresetName (file.getFileNameWithoutExtension());
                              });
}

void VocalRackAudioProcessorEditor::loadPresetFromFile (const PresetManager::Module& module)
{
    const auto ext = PresetManager::extensionFor (module);
    fileChooser = std::make_unique<juce::FileChooser> ("Preset laden (" + module.name + ")",
                                                       PresetManager::folderFor (module), "*" + ext);

    juce::Component::SafePointer<VocalRackAudioProcessorEditor> safe (this);
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe, module] (const juce::FileChooser& chooser)
                              {
                                  if (safe == nullptr)
                                      return;

                                  const auto file = chooser.getResult();
                                  if (file.existsAsFile() && safe->presetManager.load (module, file) && module.prefix.isEmpty())
                                      safe->setPresetName (file.getFileNameWithoutExtension());
                              });
}

void VocalRackAudioProcessorEditor::updateABButtons()
{
    const int slot = audioProcessor.getABSlot();
    for (int i = 0; i < 2; ++i)
        abButtons[(size_t) i].setToggleState (i == slot, juce::dontSendNotification);

    copyButton.setButtonText (slot == 0 ? "A > B" : "B > A");
    copyButton.setTooltip (slot == 0 ? "Kopieer A naar B" : "Kopieer B naar A");
}

void VocalRackAudioProcessorEditor::updateAutoGainButton()
{
    // Aan: laat zien hoeveel de rack bijstelt, bijv. "AUTO -3.2 dB"
    juce::String text ("AUTO GAIN");
    if (autoGainButton.getToggleState())
    {
        float db = audioProcessor.getAutoGainDb();
        if (std::abs (db) < 0.05f)
            db = 0.0f; // geen "-0.0"
        text = "AUTO " + juce::String (db > 0.05f ? "+" : "") + juce::String (db, 1) + " dB";
    }

    if (autoGainButton.getButtonText() != text)
        autoGainButton.setButtonText (text);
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
    if (background.isValid())
        g.drawImage (background, canvas.getLocalBounds().toFloat()); // dubbele resolutie, terug geschaald
    else
        g.fillAll (RackColours::background);

    paintHeader (g);
}

void VocalRackAudioProcessorEditor::renderBackground()
{
    const auto area = canvas.getLocalBounds();
    if (area.isEmpty())
        return;

    // Op dubbele resolutie, zodat het ook op een Retina-scherm en bij 150% scherp blijft
    const float hiRes = 2.0f;
    background = juce::Image (juce::Image::RGB, juce::roundToInt ((float) area.getWidth() * hiRes),
                              juce::roundToInt ((float) area.getHeight() * hiRes), true);
    juce::Graphics g (background);
    g.addTransform (juce::AffineTransform::scale (hiRes));

    const auto b = area.toFloat();

    // Zwart, met een heel zachte rode en gouden gloed
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff141415), b.getCentreX(), b.getY(),
                                             juce::Colour (0xff070707), b.getCentreX(), b.getBottom(), false));
    g.fillAll();

    auto blob = [&g] (juce::Colour c, float x, float y, float r, float alpha)
    {
        g.setGradientFill (juce::ColourGradient (c.withAlpha (alpha), x, y, c.withAlpha (0.0f), x + r, y, true));
        g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);
    };
    blob (RackColours::red,  b.getWidth() * 0.05f, b.getHeight() * 0.10f, 520.0f, 0.10f);
    blob (RackColours::gold, b.getWidth() * 0.95f, b.getHeight() * 0.08f, 520.0f, 0.07f);
    blob (RackColours::red,  b.getWidth() * 0.80f, b.getHeight() * 1.05f, 480.0f, 0.07f);

    // Fijn stippenraster
    g.setColour (juce::Colours::white.withAlpha (0.035f));
    for (float y = 10.0f; y < b.getHeight(); y += 20.0f)
        for (float x = 10.0f; x < b.getWidth(); x += 20.0f)
            g.fillEllipse (x - 0.8f, y - 0.8f, 1.6f, 1.6f);

    // Zachte gloed in de eigen kleur + schaduw onder elk paneel
    for (auto* s : { &eqSection, &compSection, &gateSection, &deEssSection, &satSection, &doublerSection, &delaySection, &reverbSection })
    {
        juce::Path p;
        p.addRoundedRectangle (s->getBounds().toFloat(), 14.0f);
        juce::DropShadow (s->getAccent().withAlpha (0.12f), 20, { 0, 0 }).drawForPath (g, p);
        juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 12, { 0, 6 }).drawForPath (g, p);
    }

    // Header-balk: pil met een dunne gouden rand
    auto h = headerArea.toFloat().expanded (6.0f, 2.0f);
    juce::Path hp;
    hp.addRoundedRectangle (h, h.getHeight() * 0.5f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.6f), 12, { 0, 4 }).drawForPath (g, hp);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1f1f21), 0.0f, h.getY(), juce::Colour (0xff111112), 0.0f, h.getBottom(), false));
    g.fillPath (hp);
    g.setColour (RackColours::gold.withAlpha (0.35f));
    g.strokePath (hp, juce::PathStrokeType (1.0f));

    // Signaallijn: rood - goud - rood
    {
        const float y = h.getBottom() + 6.0f;
        auto flow = chainGradient (h.getX(), h.getRight(), y);

        auto glow = flow;
        glow.multiplyOpacity (0.25f);
        g.setGradientFill (glow);
        g.fillRoundedRectangle (juce::Rectangle<float> (h.getX() + 20.0f, y - 3.0f, h.getWidth() - 40.0f, 8.0f), 4.0f);
        g.setGradientFill (flow);
        g.fillRoundedRectangle (juce::Rectangle<float> (h.getX() + 20.0f, y, h.getWidth() - 40.0f, 2.0f), 1.0f);
    }
}

juce::ColourGradient VocalRackAudioProcessorEditor::chainGradient (float x0, float x1, float y)
{
    // Loopt uit naar transparant aan de randen: rood - goud - rood
    juce::ColourGradient flow (RackColours::red.withAlpha (0.0f), x0, y, RackColours::red.withAlpha (0.0f), x1, y, false);
    flow.addColour (0.15, RackColours::red);
    flow.addColour (0.5,  RackColours::gold);
    flow.addColour (0.85, RackColours::red);
    return flow;
}

void VocalRackAudioProcessorEditor::paintHeader (juce::Graphics& g)
{
    auto h = headerArea.toFloat();

    // Logo: rond snoepje met een regenboog-geluidsgolf
    const float d = juce::jmin (34.0f, h.getHeight() - 2.0f);
    const auto badge = juce::Rectangle<float> (d, d).withCentre ({ h.getX() + d * 0.5f + 2.0f, h.getCentreY() });
    g.setColour (RackColours::red.withAlpha (0.25f));
    g.fillEllipse (badge.expanded (3.0f));
    g.setGradientFill (juce::ColourGradient (RackColours::red.brighter (0.25f), badge.getX(), badge.getY(),
                                             RackColours::red.darker (0.5f), badge.getRight(), badge.getBottom(), false));
    g.fillEllipse (badge);
    g.setColour (RackColours::gold);
    g.drawEllipse (badge.reduced (0.75f), 1.5f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.45f), 0.0f, badge.getY(),
                                             juce::Colours::white.withAlpha (0.0f), 0.0f, badge.getCentreY(), false));
    g.fillEllipse (badge.reduced (d * 0.12f, d * 0.06f).withTrimmedBottom (d * 0.45f));

    const juce::Colour barColours[] { RackColours::gold, juce::Colours::white, juce::Colours::white, juce::Colours::white, RackColours::gold };
    const float barW = d * 0.09f, gap = d * 0.055f;
    const float heights[] { 0.28f, 0.52f, 0.74f, 0.52f, 0.28f };
    float bx = badge.getCentreX() - (5.0f * barW + 4.0f * gap) * 0.5f;
    for (int i = 0; i < 5; ++i)
    {
        const float bh = d * heights[i];
        g.setColour (barColours[i]);
        g.fillRoundedRectangle (juce::Rectangle<float> (bx, badge.getCentreY() - bh * 0.5f, barW, bh), barW * 0.5f);
        bx += barW + gap;
    }

    // Regenboog-titel in een ronde letter + ondertitel met versie
    auto text = h.withLeft (badge.getRight() + 10.0f).withWidth (176.0f);
    const auto logoFont = RackColours::titleFont (19.0f).withExtraKerningFactor (0.08f);
    const auto logoArea = text.withTrimmedBottom (h.getHeight() * 0.40f).translated (0.0f, 4.0f);
    const float logoW = juce::GlyphArrangement::getStringWidth (logoFont, "VOCAL RACK");
    g.setFont (logoFont);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawText ("VOCAL RACK", logoArea.translated (0.0f, 1.5f), juce::Justification::bottomLeft);
    // Goud met een lichte glans in het midden
    juce::ColourGradient goldText (RackColours::gold.darker (0.15f), logoArea.getX(), 0.0f,
                                   RackColours::gold.darker (0.15f), logoArea.getX() + logoW, 0.0f, false);
    goldText.addColour (0.45, juce::Colour (0xfff6e3a1));
    g.setGradientFill (goldText);
    g.drawText ("VOCAL RACK", logoArea, juce::Justification::bottomLeft);

    g.setColour (RackColours::textDim);
    g.setFont (g.getCurrentFont().withHeight (9.5f).withExtraKerningFactor (0.14f));
    g.drawText (juce::String ("CHANNEL STRIP  v") + JucePlugin_VersionString,
                text.withTrimmedTop (h.getHeight() * 0.62f), juce::Justification::topLeft);
}

void VocalRackAudioProcessorEditor::layoutCanvas()
{
    auto r = canvas.getLocalBounds().reduced (12);
    headerArea = r.removeFromTop (40).reduced (6, 0);
    {
        // VOCAL RACK | Preset | A B kopie | meters | Size
        auto h = headerArea;
        h.removeFromLeft (200);
        presetButton.setBounds (h.removeFromLeft (220).withSizeKeepingCentre (220, 26));
        h.removeFromLeft (12);
        auto ab = h.removeFromLeft (130).withSizeKeepingCentre (130, 26);
        abButtons[0].setBounds (ab.removeFromLeft (32));
        abButtons[1].setBounds (ab.removeFromLeft (32));
        ab.removeFromLeft (6);
        copyButton.setBounds (ab);
        h.removeFromLeft (12);
        phaseButton.setBounds (h.removeFromLeft (32).withSizeKeepingCentre (32, 26));
        h.removeFromLeft (6);
        autoGainButton.setBounds (h.removeFromLeft (124).withSizeKeepingCentre (124, 26));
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

    renderBackground();
}

void VocalRackAudioProcessorEditor::timerCallback()
{
    for (auto* s : { &gateSection, &eqSection, &compSection, &deEssSection, &satSection, &doublerSection, &delaySection, &reverbSection })
        s->refresh();

    levelMeters.refresh();
    updateAutoGainButton();

    // A/B kan ook van buitenaf veranderen (bijv. preset geladen): knoppen bijwerken
    if (abButtons[(size_t) audioProcessor.getABSlot()].getToggleState() == false)
        updateABButtons();

    eqGraph.refresh();
    eqStrip.refresh();
    eqFaders.refresh();
    multibandPanel.refresh();
}

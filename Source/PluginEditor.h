#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <memory>
#include <vector>
#include <array>

#include "PluginProcessor.h"
#include "LookAndFeel.h"
#include "EQGraph.h"
#include "EQStrip.h"
#include "EQFaders.h"
#include "MultibandPanel.h"
#include "PresetManager.h"

using APVTS = juce::AudioProcessorValueTreeState;

// Eén bedieningselement: maakt automatisch een knop, schakelaar of keuzemenu
// afhankelijk van het type parameter.
class ParamControl : public juce::Component
{
public:
    ParamControl (APVTS& apvts, const juce::String& paramId, juce::Colour accent);
    void resized() override;

private:
    enum class Kind { knob, toggle, combo };
    Kind kind = Kind::knob;

    juce::Label label;
    juce::Slider slider;
    juce::ToggleButton toggle;
    juce::ComboBox combo;

    // Attachments na de controls, zodat ze eerst worden opgeruimd
    std::unique_ptr<APVTS::SliderAttachment> sliderAttachment;
    std::unique_ptr<APVTS::ButtonAttachment> buttonAttachment;
    std::unique_ptr<APVTS::ComboBoxAttachment> comboAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ParamControl)
};

// Een paneel per effect: titel, aan/uit-schakelaar, raster met knoppen en optionele GR-meters.
class Section : public juce::Component
{
public:
    // Een lege string in paramIds laat een vakje in het raster leeg.
    Section (APVTS& apvts, const juce::String& title, const juce::String& bypassId,
             const juce::StringArray& paramIds, int columns, juce::Colour accent);

    void addMeter (const juce::String& name, std::function<float()> getGainReductionDb);
    // Eigen inhoud i.p.v. knoppen (bijv. de EQ-grafiek). dimWhenOff = doorzichtig als de module uit staat.
    void setContent (juce::Component& component, bool dimWhenOff = false);
    void refresh(); // wordt ~30x per seconde aangeroepen door de editor

    // Zet een PRESETS-knop in de kop; onClick krijgt de knop mee (om het menu eronder te tonen)
    void enablePresets (std::function<void (juce::Component&)> onClick);

    juce::Colour getAccent() const { return accent; }

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::TextButton presetsButton;

    struct Meter
    {
        juce::String name;
        std::function<float()> get;
        float shown = 0.0f;
    };

    juce::String title;
    juce::Colour accent;
    int columns = 1;
    bool hasBypass = false;

    juce::ToggleButton bypass;
    std::unique_ptr<APVTS::ButtonAttachment> bypassAttachment;
    std::vector<std::unique_ptr<ParamControl>> controls;
    std::vector<Meter> meters;
    juce::Component* content = nullptr;
    bool dimContent = false;
    bool lastOn = true; // om de LED opnieuw te tekenen als de module aan/uit gaat
    juce::Rectangle<int> titleArea, meterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Section)
};

// EQ-paneel: grafiek links, rechts de knoppen (channel strip) óf de faders (Parametric EQ 2-stijl).
// Met KNOBS / FADERS wissel je; de keuze wordt in het project onthouden.
class EQPanel : public juce::Component
{
public:
    EQPanel (APVTS& stateToUse, juce::Component& graphToUse, juce::Component& stripToUse, juce::Component& fadersToUse)
        : apvts (stateToUse), graph (graphToUse), strip (stripToUse), faders (fadersToUse)
    {
        addAndMakeVisible (graph);
        addChildComponent (strip);
        addChildComponent (faders);

        const char* names[2] { "KNOBS", "FADERS" };
        for (int i = 0; i < 2; ++i)
        {
            auto& t = tabs[(size_t) i];
            t.setButtonText (names[i]);
            t.setClickingTogglesState (false);
            t.setColour (juce::TextButton::buttonColourId, RackColours::track);
            t.setColour (juce::TextButton::buttonOnColourId, RackColours::eq);
            t.setColour (juce::TextButton::textColourOffId, RackColours::textDim);
            t.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
            t.setConnectedEdges (i == 0 ? juce::Button::ConnectedOnRight : juce::Button::ConnectedOnLeft);
            t.onClick = [this, i] { setView (i); };
            addAndMakeVisible (t);
        }

        setView ((int) apvts.state.getProperty ("eqView", 1)); // standaard: faders
    }

    void setView (int newView)
    {
        view = juce::jlimit (0, 1, newView);
        strip.setVisible (view == 0);
        faders.setVisible (view == 1);
        for (int i = 0; i < 2; ++i)
            tabs[(size_t) i].setToggleState (i == view, juce::dontSendNotification);
        apvts.state.setProperty ("eqView", view, nullptr);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        graph.setBounds (r.removeFromLeft (juce::roundToInt ((float) r.getWidth() * 0.36f)));
        r.removeFromLeft (10);

        auto tabRow = r.removeFromTop (22);
        auto tabArea = tabRow.removeFromRight (150);
        tabs[0].setBounds (tabArea.removeFromLeft (75));
        tabs[1].setBounds (tabArea);
        r.removeFromTop (4);

        strip.setBounds (r);
        faders.setBounds (r);
    }

private:
    APVTS& apvts;
    juce::Component& graph;
    juce::Component& strip;
    juce::Component& faders;
    std::array<juce::TextButton, 2> tabs;
    int view = 1;
};

// In- en output-meters in de header: piek met hold-streepje en rood clip-lampje boven 0 dB
class LevelMeters : public juce::Component
{
public:
    explicit LevelMeters (VocalRackAudioProcessor& p) : audioProcessor (p) {}

    void refresh()
    {
        update (input, audioProcessor.takeInputPeak());
        update (output, audioProcessor.takeOutputPeak());
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        drawMeter (g, "IN", input, r.removeFromTop (r.getHeight() * 0.5f).reduced (0.0f, 2.0f));
        drawMeter (g, "OUT", output, r.reduced (0.0f, 2.0f));
    }

private:
    struct State
    {
        float level = 0.0f, hold = 0.0f;
        int holdFrames = 0, clipFrames = 0;
    };

    static void update (State& s, float peak)
    {
        s.level = juce::jmax (peak, s.level * 0.82f);

        if (peak >= s.hold) { s.hold = peak; s.holdFrames = 30; }
        else if (--s.holdFrames <= 0) s.hold *= 0.92f;

        if (peak >= 1.0f) s.clipFrames = 60;      // 2 seconden rood
        else if (s.clipFrames > 0) --s.clipFrames;
    }

    static float toX (float gain, juce::Rectangle<float> bar)
    {
        const float db = juce::Decibels::gainToDecibels (gain, -60.0f);
        return bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, juce::jmap (db, -60.0f, 6.0f, 0.0f, 1.0f));
    }

    static void drawMeter (juce::Graphics& g, const juce::String& name, const State& s, juce::Rectangle<float> area)
    {
        g.setColour (RackColours::textDim);
        g.setFont (g.getCurrentFont().withHeight (10.5f).boldened());
        g.drawText (name, area.removeFromLeft (30.0f), juce::Justification::centredLeft);

        auto clip = area.removeFromRight (12.0f);
        area.removeFromRight (4.0f);
        auto bar = area;

        g.setColour (RackColours::track);
        g.fillRoundedRectangle (bar, 2.0f);

        // Zilver tot -12 dB, goud tot -3 dB, daarboven rood
        juce::ColourGradient grad (juce::Colour (0xffbdbdc2), bar.getX(), 0.0f, juce::Colour (0xffd7263d), bar.getRight(), 0.0f, false);
        grad.addColour ((double) juce::jmap (-12.0f, -60.0f, 6.0f, 0.0f, 1.0f), juce::Colour (0xffbdbdc2));
        grad.addColour ((double) juce::jmap (-3.0f, -60.0f, 6.0f, 0.0f, 1.0f), juce::Colour (0xffd4af37));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bar.withRight (toX (s.level, bar)), 2.0f);

        g.setColour (RackColours::text);
        g.fillRect (juce::Rectangle<float> (toX (s.hold, bar) - 1.0f, bar.getY(), 2.0f, bar.getHeight()));

        // 0 dB-streepje
        g.setColour (RackColours::textDim.withAlpha (0.6f));
        g.fillRect (juce::Rectangle<float> (toX (1.0f, bar), bar.getY(), 1.0f, bar.getHeight()));

        g.setColour (s.clipFrames > 0 ? juce::Colour (0xffd7263d) : RackColours::track);
        g.fillRoundedRectangle (clip, 2.0f);
    }

    VocalRackAudioProcessor& audioProcessor;
    State input, output;
};

class VocalRackAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit VocalRackAudioProcessorEditor (VocalRackAudioProcessor&);
    ~VocalRackAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Alles wordt op dit formaat ontworpen en daarna geschaald naar de venstergrootte
    static constexpr int baseWidth = 1400;
    static constexpr int baseHeight = 980;

private:
    // Het "canvas": bevat alle panelen op het basisformaat, de editor schaalt het
    class Canvas : public juce::Component
    {
    public:
        explicit Canvas (VocalRackAudioProcessorEditor& e) : editor (e) {}
        void paint (juce::Graphics& g) override { editor.paintCanvas (g); }
        void resized() override { editor.layoutCanvas(); }
    private:
        VocalRackAudioProcessorEditor& editor;
    };

    void timerCallback() override;
    void paintCanvas (juce::Graphics&);
    void renderBackground();    // achtergrond + schaduwen een keer tekenen en bewaren
    void paintHeader (juce::Graphics&);
    static juce::ColourGradient chainGradient (float x0, float x1, float y); // regenboog in de volgorde van de keten
    void layoutCanvas();
    void setScale (float scale);
    void updateABButtons();

    // Presets: module = PresetManager::fullRack() of een van PresetManager::modules()
    void showPresetMenu (const PresetManager::Module& module, juce::Component& target);
    void savePresetAs (const PresetManager::Module& module);
    void loadPresetFromFile (const PresetManager::Module& module);
    void setPresetName (const juce::String& name);
    static float defaultScale();
    static float screenFitScale();

    VocalRackAudioProcessor& audioProcessor;
    VocalRackLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltipWindow { this, 700 };

    Canvas canvas { *this };
    EQGraph eqGraph;
    EQStrip eqStrip;
    EQFaders eqFaders;
    EQPanel eqPanel;
    MultibandPanel multibandPanel;

    Section gateSection, eqSection, compSection, deEssSection, satSection, doublerSection, delaySection, reverbSection;
    juce::ComboBox sizeBox;
    juce::TextButton presetButton;
    PresetManager presetManager;
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::array<juce::TextButton, 2> abButtons;
    juce::TextButton copyButton;

    // Phase flip (Ø) en auto-gain in de kop
    juce::TextButton phaseButton, autoGainButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> phaseAttachment, autoGainAttachment;
    void updateAutoGainButton();
    LevelMeters levelMeters;
    juce::Rectangle<int> headerArea;
    juce::Image background;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalRackAudioProcessorEditor)
};

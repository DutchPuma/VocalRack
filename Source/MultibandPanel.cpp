#include "MultibandPanel.h"
#include "LookAndFeel.h"

#include <algorithm>
#include <cmath>

namespace
{
    const juce::Colour knobCap { 0xff3a424b };        // donkere knoppen zoals in Fruity
    const juce::Colour graphBg { 0xff1a1e23 };
    const juce::Colour graphGrid { 0xff2a3038 };

    juce::String freqText (float hz)
    {
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + "k"
                             : juce::String (juce::roundToInt (hz));
    }
}

//==============================================================================
// PanelKnob
//==============================================================================
PanelKnob::PanelKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
                      const juce::String& caption, juce::Colour colour, bool hardwareStyle)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 14);
    slider.setColour (juce::Slider::rotarySliderFillColourId, colour);
    if (hardwareStyle)
        slider.getProperties().set ("hardware", true);
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);

    if (auto* p = state.getParameter (paramId))
    {
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        slider.setTooltip (p->getName (64));
    }

    label.setText (caption, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (label.getFont().withHeight (11.5f).boldened());
    label.setColour (juce::Label::textColourId, RackColours::text.withAlpha (0.85f));
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);
}

void PanelKnob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromBottom (14));
    slider.setBounds (r);
}

//==============================================================================
// MultibandGraph
//==============================================================================
MultibandGraph::MultibandGraph (VocalRackAudioProcessor& p)
    : audioProcessor (p)
{
    for (int e = 0; e < numEdges; ++e)
        edgeParams[(size_t) e] = p.apvts.getParameter (ParamIDs::band (bandOf (e), isEnd (e) ? ParamIDs::sHi : ParamIDs::sLo));
}

juce::Colour MultibandGraph::bandColour (int band)
{
    static const juce::Colour colours[] {
        juce::Colour (0xffff5a6e), // low  - rood
        juce::Colour (0xffe86ad6), // mid  - roze
        juce::Colour (0xff7aa7ff)  // high - blauw
    };
    return colours[juce::jlimit (0, 2, band)];
}

float MultibandGraph::freqToX (float freq) const
{
    const float t = std::log (juce::jlimit (20.0f, 20000.0f, freq) / 20.0f) / std::log (1000.0f);
    return plot.getX() + plot.getWidth() * t;
}

float MultibandGraph::xToFreq (float x) const
{
    const float t = juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / juce::jmax (1.0f, plot.getWidth()));
    return 20.0f * std::pow (1000.0f, t);
}

int MultibandGraph::edgeAt (juce::Point<float> position) const
{
    // Bovenste helft: eind-randen (To) hebben voorrang, onderste helft: begin-randen (From)
    const bool upper = position.y < plot.getCentreY();
    int best = -1;
    float bestScore = 1.0e9f;

    for (int e = 0; e < numEdges; ++e)
    {
        const float dx = std::abs (freqToX (edges[(size_t) e]) - position.x);
        if (dx > 8.0f)
            continue;

        const float score = dx + (isEnd (e) == upper ? 0.0f : 6.0f);
        if (score < bestScore)
        {
            best = e;
            bestScore = score;
        }
    }
    return best;
}

void MultibandGraph::refresh()
{
    auto& apvts = audioProcessor.apvts;
    const auto raw = [&apvts] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };
    const double sr = audioProcessor.getSampleRate() > 0.0 ? audioProcessor.getSampleRate() : 44100.0;

    enabled = raw (ParamIDs::mbOn) > 0.5f;

    for (int b = 0; b < 3; ++b)
    {
        const auto range = MultibandCompressor::effectiveRange (raw (ParamIDs::band (b, ParamIDs::sLo)),
                                                                raw (ParamIDs::band (b, ParamIDs::sHi)), sr);
        edges[(size_t) b * 2] = range.first;
        edges[(size_t) b * 2 + 1] = range.second;

        modes[(size_t) b] = juce::roundToInt (raw (ParamIDs::band (b, ParamIDs::sMode)));
        const float target = enabled ? audioProcessor.getBandReduction (b) : 0.0f;
        auto& g = shownGr[(size_t) b];
        g = target > g ? target : g * 0.85f + target * 0.15f;
    }

    repaint();
}

void MultibandGraph::resized()
{
    plot = getLocalBounds().toFloat().reduced (6.0f, 6.0f).withTrimmedTop (12.0f);
}

void MultibandGraph::paint (juce::Graphics& g)
{
    // Achtergrond + raster
    g.setColour (graphBg);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);

    g.setColour (graphGrid);
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        g.drawVerticalLine (juce::roundToInt (freqToX (f)), plot.getY(), plot.getBottom());
    for (int i = 1; i < 6; ++i)
        g.drawHorizontalLine (juce::roundToInt (plot.getY() + plot.getHeight() * (float) i / 6.0f), plot.getX(), plot.getRight());

    const float alpha = enabled ? 1.0f : 0.35f;
    const float bottom = plot.getBottom();
    const float slope = plot.getWidth() * 0.035f;

    // De drie banden als trapezium; elke band heeft zijn eigen begin en eind.
    // Overlappen of gaten zijn toegestaan; de bovenkant zakt mee met de gain reduction.
    for (int b = 0; b < 3; ++b)
    {
        const float x1 = freqToX (edges[(size_t) b * 2]);
        const float x2 = freqToX (edges[(size_t) b * 2 + 1]);
        const bool leftEdge = x1 <= plot.getX() + 1.0f;
        const bool rightEdge = x2 >= plot.getRight() - 1.0f;
        const float edge = juce::jmax (0.0f, juce::jmin (slope, (x2 - x1) * 0.35f));

        const float grDrop = juce::jlimit (0.0f, 1.0f, shownGr[(size_t) b] / 24.0f) * plot.getHeight() * 0.6f;
        const float top = plot.getY() + 6.0f + grDrop;

        juce::Path p;
        p.startNewSubPath (x1, bottom);
        p.lineTo (leftEdge ? x1 : x1 + edge, top);
        p.lineTo (rightEdge ? x2 : x2 - edge, top);
        p.lineTo (x2, bottom);

        const auto colour = bandColour (b);
        const int mode = modes[(size_t) b];

        if (mode == 1) // mute
        {
            g.setColour (colour.withAlpha (0.25f * alpha));
            g.strokePath (p, juce::PathStrokeType (1.5f));
        }
        else if (mode == 2) // bypass
        {
            g.setColour (RackColours::textDim.withAlpha (0.7f * alpha));
            g.strokePath (p, juce::PathStrokeType (1.5f));
        }
        else
        {
            auto fill = p;
            fill.closeSubPath();
            g.setColour (colour.withAlpha (0.14f * alpha));
            g.fillPath (fill);
            g.setColour (colour.withAlpha (alpha));
            g.strokePath (p, juce::PathStrokeType (2.0f));
        }
    }

    // Grepen: eind-rand (To) bovenaan, begin-rand (From) onderaan, in de kleur van de band
    g.setFont (g.getCurrentFont().withHeight (10.0f));
    for (int e = 0; e < numEdges; ++e)
    {
        const float x = freqToX (edges[(size_t) e]);
        const bool active = e == hovered || std::find (dragging.begin(), dragging.end(), e) != dragging.end();
        const auto colour = bandColour (bandOf (e));

        if (active)
        {
            g.setColour (colour.withAlpha (0.8f));
            g.drawVerticalLine (juce::roundToInt (x), plot.getY() - 4.0f, plot.getBottom());

            g.setColour (RackColours::text);
            g.drawText (freqText (edges[(size_t) e]), juce::Rectangle<float> (x - 26.0f, 0.0f, 52.0f, 12.0f),
                        juce::Justification::centred);
        }

        const float y = isEnd (e) ? plot.getY() + 1.0f : plot.getBottom() - 9.0f;
        const auto grip = juce::Rectangle<float> (active ? 10.0f : 8.0f, 8.0f).withCentre ({ x, y + 4.0f });
        g.setColour (colour.withAlpha (active ? 1.0f : 0.75f * alpha));
        g.fillRoundedRectangle (grip, 2.0f);
    }
}

void MultibandGraph::mouseMove (const juce::MouseEvent& e)
{
    const int h = edgeAt (e.position);
    if (h != hovered)
    {
        hovered = h;
        setMouseCursor (h >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void MultibandGraph::mouseExit (const juce::MouseEvent&)
{
    hovered = -1;
    setMouseCursor (juce::MouseCursor::NormalCursor);
    repaint();
}

void MultibandGraph::mouseDown (const juce::MouseEvent& e)
{
    dragging.clear();

    const int edge = edgeAt (e.position);
    if (edge < 0)
        return;

    dragging.push_back (edge);

    // Shift: randen die op dezelfde plek liggen gaan mee (zoals één scheiding)
    if (e.mods.isShiftDown())
    {
        const float x = freqToX (edges[(size_t) edge]);
        for (int other = 0; other < numEdges; ++other)
            if (other != edge && std::abs (freqToX (edges[(size_t) other]) - x) < 1.5f)
                dragging.push_back (other);
    }

    for (int d : dragging)
        edgeParams[(size_t) d]->beginChangeGesture();
}

void MultibandGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging.empty())
        return;

    const float hz = xToFreq (e.position.x);
    for (int d : dragging)
    {
        auto* p = edgeParams[(size_t) d];
        const auto& range = p->getNormalisableRange();
        p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (range.start, range.end, hz)));
    }
    refresh();
}

void MultibandGraph::mouseUp (const juce::MouseEvent&)
{
    for (int d : dragging)
        edgeParams[(size_t) d]->endChangeGesture();
    dragging.clear();
    repaint();
}

//==============================================================================
// BandPanel
//==============================================================================
BandPanel::BandPanel (VocalRackAudioProcessor& p, int bandIndex)
    : audioProcessor (p), band (bandIndex)
{
    using namespace ParamIDs;
    auto& state = p.apvts;

    const char* modeText[3]    { "A", "M", "B" };
    const char* modeTooltip[3] { "Actief: band wordt gecomprimeerd", "Mute: band uit", "Bypass: band door zonder compressie" };

    for (int i = 0; i < 3; ++i)
    {
        auto& b = modeButtons[(size_t) i];
        b.setButtonText (modeText[i]);
        b.setTooltip (modeTooltip[i]);
        b.setClickingTogglesState (false);
        b.setColour (juce::TextButton::buttonColourId, RackColours::track);
        b.setColour (juce::TextButton::buttonOnColourId, i == 0 ? juce::Colour (0xffffc93c) : RackColours::text);
        b.setColour (juce::TextButton::textColourOffId, RackColours::textDim);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
        b.onClick = [this, i] { setMode (i); };
        addAndMakeVisible (b);
    }

    if (auto* modeParam = state.getParameter (ParamIDs::band (band, sMode)))
    {
        modeAttachment = std::make_unique<juce::ParameterAttachment> (*modeParam, [this] (float v)
        {
            mode = juce::jlimit (0, 2, juce::roundToInt (v));
            for (int i = 0; i < 3; ++i)
                modeButtons[(size_t) i].setToggleState (i == mode, juce::dontSendNotification);
            repaint();
        });
        modeAttachment->sendInitialUpdate();
    }

    const char* suffixes[6] { sThresh, sRatio, sKnee, sAttack, sRelease, sMakeup };
    const char* captions[6] { "THRES", "RATIO", "KNEE", "ATT", "REL", "GAIN" };

    for (size_t i = 0; i < 6; ++i)
    {
        knobs[i] = std::make_unique<PanelKnob> (state, ParamIDs::band (band, suffixes[i]), captions[i], knobCap, true);
        addAndMakeVisible (*knobs[i]);
    }
}

void BandPanel::setMode (int newMode)
{
    if (modeAttachment != nullptr)
        modeAttachment->setValueAsCompleteGesture ((float) newMode);
}

void BandPanel::refresh()
{
    const bool on = audioProcessor.apvts.getRawParameterValue (ParamIDs::mbOn)->load() > 0.5f;
    const float target = on ? audioProcessor.getBandReduction (band) : 0.0f;
    shownGr = target > shownGr ? target : shownGr * 0.85f + target * 0.15f;
    repaint (meterArea);
}

void BandPanel::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (RackColours::faceplate);
    g.fillRoundedRectangle (bounds, 6.0f);

    const auto colour = MultibandGraph::bandColour (band);
    const char* names[3] { "LOW BAND", "MID BAND", "HIGH BAND" };

    g.setColour (colour.withAlpha (mode == 0 ? 1.0f : 0.4f));
    g.setFont (g.getCurrentFont().withHeight (15.0f).boldened());
    g.drawText (names[band], titleArea, juce::Justification::centredLeft);

    // Gain reduction-meter (0..24 dB, groeit van boven naar beneden)
    auto bar = meterArea.toFloat();
    g.setColour (RackColours::background);
    g.fillRoundedRectangle (bar, 3.0f);
    const float frac = juce::jlimit (0.0f, 1.0f, shownGr / 24.0f);
    g.setColour (colour);
    g.fillRoundedRectangle (bar.withHeight (bar.getHeight() * frac), 3.0f);

    g.setColour (RackColours::textDim);
    g.setFont (g.getCurrentFont().withHeight (10.0f));
    g.drawText ("GR", meterArea.withY (meterArea.getBottom() + 1).withHeight (12), juce::Justification::centred);
}

void BandPanel::resized()
{
    auto r = getLocalBounds().reduced (6, 4);

    // Kop: A M B + naam
    auto header = r.removeFromTop (24);
    for (auto& b : modeButtons)
    {
        b.setBounds (header.removeFromLeft (22).reduced (1, 2));
    }
    header.removeFromLeft (8);
    titleArea = header;

    // Meter rechts
    r.removeFromTop (4);
    auto meterCol = r.removeFromRight (16);
    meterArea = meterCol.withTrimmedBottom (14);
    r.removeFromRight (4);

    // 2 rijen van 3 knoppen
    const int cellW = r.getWidth() / 3;
    const int cellH = r.getHeight() / 2;
    for (size_t i = 0; i < 6; ++i)
    {
        const int col = (int) i % 3;
        const int row = (int) i / 3;
        knobs[i]->setBounds (r.getX() + col * cellW, r.getY() + row * cellH, cellW, cellH);
    }
}

//==============================================================================
// MultibandPanel
//==============================================================================
MultibandPanel::MultibandPanel (VocalRackAudioProcessor& p)
    : mixKnob (p.apvts, ParamIDs::mbMix, "MIX", knobCap, true),
      gainKnob (p.apvts, ParamIDs::mbGain, "GAIN", knobCap, true),
      graph (p)
{
    // Per band twee knoppen: FROM (begin) en TO (eind), in de kleur van de band
    for (int e = 0; e < 6; ++e)
    {
        const int b = e / 2;
        const bool isTo = (e % 2) == 1;
        edgeKnobs[(size_t) e] = std::make_unique<PanelKnob> (p.apvts, ParamIDs::band (b, isTo ? ParamIDs::sHi : ParamIDs::sLo),
                                                             isTo ? "TO" : "FROM", MultibandGraph::bandColour (b), false);
        addAndMakeVisible (*edgeKnobs[(size_t) e]);
    }

    limiterButton.setColour (juce::ToggleButton::tickColourId, RackColours::comp);
    limiterButton.setTooltip ("Limiter na de multiband (plafond -0.3 dB)");
    addAndMakeVisible (limiterButton);
    limiterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ParamIDs::mbLimiter, limiterButton);

    limiterLabel.setText ("LIMITER", juce::dontSendNotification);
    limiterLabel.setJustificationType (juce::Justification::centred);
    limiterLabel.setFont (limiterLabel.getFont().withHeight (11.5f).boldened());
    limiterLabel.setColour (juce::Label::textColourId, RackColours::text.withAlpha (0.85f));
    addAndMakeVisible (limiterLabel);

    addAndMakeVisible (mixKnob);
    addAndMakeVisible (gainKnob);
    addAndMakeVisible (graph);

    for (int b = 0; b < 3; ++b)
    {
        bands[(size_t) b] = std::make_unique<BandPanel> (p, b);
        addAndMakeVisible (*bands[(size_t) b]);
    }
}

void MultibandPanel::refresh()
{
    graph.refresh();
    for (auto& b : bands)
        b->refresh();
}

void MultibandPanel::paint (juce::Graphics& g)
{
    // Blok rond grafiek + knoppen
    g.setColour (RackColours::faceplate);
    g.fillRoundedRectangle (graphBlock.toFloat(), 6.0f);
    g.fillRoundedRectangle (leftArea.toFloat(), 6.0f);

    // Gekleurde haak onder elk knoppen-paar (zoals in Fruity): welke band ze begrenzen
    const int pairW = knobRow.getWidth() / 3;
    const float y = (float) knobRow.getBottom() + 3.0f;

    for (int b = 0; b < 3; ++b)
    {
        const float x1 = (float) (knobRow.getX() + pairW * b) + 10.0f;
        const float x2 = (float) (knobRow.getX() + pairW * (b + 1)) - 10.0f;

        juce::Path bracket;
        bracket.startNewSubPath (x1, y + 6.0f);
        bracket.lineTo (x1 + 4.0f, y);
        bracket.lineTo (x2 - 4.0f, y);
        bracket.lineTo (x2, y + 6.0f);

        g.setColour (MultibandGraph::bandColour (b));
        g.strokePath (bracket, juce::PathStrokeType (2.0f));
    }
}

void MultibandPanel::resized()
{
    auto r = getLocalBounds();

    // Links: LIMITER + GAIN
    leftArea = r.removeFromLeft (84);
    {
        auto a = leftArea.reduced (4, 6);
        limiterLabel.setBounds (a.removeFromTop (16));
        limiterButton.setBounds (a.removeFromTop (26));
        a.removeFromTop (4);
        mixKnob.setBounds (a.removeFromTop (a.getHeight() / 2));
        gainKnob.setBounds (a);
    }
    r.removeFromLeft (8);

    // Midden: grafiek met daaronder per band FROM en TO
    graphBlock = r.removeFromLeft (juce::roundToInt ((float) r.getWidth() * 0.34f));
    {
        auto a = graphBlock.reduced (6, 6);
        knobRow = a.removeFromBottom (juce::jmin (96, a.getHeight() / 2)).withTrimmedBottom (10);
        a.removeFromBottom (4);
        graph.setBounds (a);

        const int cellW = knobRow.getWidth() / 6;
        auto row = knobRow;
        for (auto& k : edgeKnobs)
            k->setBounds (row.removeFromLeft (cellW));
    }
    r.removeFromLeft (8);

    // Rechts: de drie bandpanelen
    const int bandW = (r.getWidth() - 16) / 3;
    for (auto& b : bands)
    {
        b->setBounds (r.removeFromLeft (bandW));
        r.removeFromLeft (8);
    }
}

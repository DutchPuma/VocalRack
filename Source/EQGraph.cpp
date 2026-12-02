#include "EQGraph.h"
#include "LookAndFeel.h"

#include <algorithm>
#include <cmath>

EQGraph::EQGraph (VocalRackAudioProcessor& p)
    : audioProcessor (p)
{
    for (int b = 0; b < VocalEQ::numBands; ++b)
    {
        auto& bp = params[(size_t) b];
        bp.on   = p.apvts.getParameter (ParamIDs::eqBand (b, ParamIDs::sOn));
        bp.freq = p.apvts.getParameter (ParamIDs::eqBand (b, ParamIDs::sFreq));
        bp.gain = p.apvts.getParameter (ParamIDs::eqBand (b, ParamIDs::sGain));
        bp.q    = p.apvts.getParameter (ParamIDs::eqBand (b, ParamIDs::sQ));
        bp.type = p.apvts.getParameter (ParamIDs::eqBand (b, ParamIDs::sType));
        jassert (bp.on != nullptr && bp.freq != nullptr && bp.gain != nullptr && bp.q != nullptr && bp.type != nullptr);
    }

    settings = audioProcessor.getEqSettings();
    eqEnabled = audioProcessor.isEqOn();
    displaySampleRate = sampleRateForDisplay();
}

juce::Colour EQGraph::bandColour (int band)
{
    return RackColours::eqBand (band); // zelfde kleuren als de knoppen in de channel strip
}

//==============================================================================
// Omrekenen tussen pixels en Hz / dB
//==============================================================================
float EQGraph::freqToX (float freq) const
{
    const float t = std::log (freq / minFreq) / std::log (maxFreq / minFreq);
    return plot.getX() + plot.getWidth() * t;
}

float EQGraph::xToFreq (float x) const
{
    const float t = juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / juce::jmax (1.0f, plot.getWidth()));
    return minFreq * std::pow (maxFreq / minFreq, t);
}

float EQGraph::gainToY (float db) const
{
    return juce::jmap (db, -eqMaxGainDb, eqMaxGainDb, plot.getBottom(), plot.getY());
}

float EQGraph::yToGain (float y) const
{
    return juce::jmap (y, plot.getBottom(), plot.getY(), -eqMaxGainDb, eqMaxGainDb);
}

juce::Point<float> EQGraph::nodePosition (int band) const
{
    const auto& b = settings[(size_t) band];
    const float x = freqToX (juce::jlimit (minFreq, maxFreq, b.freq));
    const float y = VocalEQ::usesGain (b.type) ? gainToY (juce::jlimit (-eqMaxGainDb, eqMaxGainDb, b.gainDb))
                                             : gainToY (0.0f); // cut/notch/band pass zitten op de 0 dB-lijn
    return { x, y };
}

int EQGraph::nodeAt (juce::Point<float> position) const
{
    // Achterstevoren, zodat het bovenste bolletje wint als ze overlappen
    for (int b = VocalEQ::numBands - 1; b >= 0; --b)
        if (nodePosition (b).getDistanceFrom (position) <= 12.0f)
            return b;

    return -1;
}

double EQGraph::sampleRateForDisplay() const
{
    const double sr = audioProcessor.getSampleRate();
    return sr > 0.0 ? sr : 44100.0;
}

//==============================================================================
// Curves
//==============================================================================
void EQGraph::refresh()
{
    updateSpectrum();

    soloBand = audioProcessor.getEqSolo();

    const auto newSettings = audioProcessor.getEqSettings();
    const bool newEnabled = audioProcessor.isEqOn();
    const double newSampleRate = sampleRateForDisplay();

    if (newSettings != settings || newEnabled != eqEnabled || ! sameValue (newSampleRate, displaySampleRate))
    {
        settings = newSettings;
        eqEnabled = newEnabled;
        displaySampleRate = newSampleRate;
        rebuildCurves();
    }

    repaint(); // analyzer beweegt altijd mee
}

void EQGraph::updateSpectrum()
{
    // Nieuwe audio uit de FIFO halen en in de ringbuffer zetten
    const int got = audioProcessor.spectrumFifo.pull (incoming.data(), (int) incoming.size());
    for (int i = 0; i < got; ++i)
    {
        ring[(size_t) ringPos] = incoming[(size_t) i];
        ringPos = (ringPos + 1) % fftSize;
    }

    // Laatste 2048 samples op volgorde, met venster, door de FFT
    for (int i = 0; i < fftSize; ++i)
        fftData[(size_t) i] = ring[(size_t) ((ringPos + i) % fftSize)];
    std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);

    window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    // Naar dB, snel omhoog en rustig terugvallen
    const float norm = (float) fftSize * 0.25f; // volle sinus = 0 dB (Hann-venster)
    for (size_t bin = 0; bin < spectrumDb.size(); ++bin)
    {
        const float db = juce::Decibels::gainToDecibels (fftData[bin] / norm, -120.0f);
        auto& s = spectrumDb[bin];
        s = db > s ? db : juce::jmax (db, s - 1.2f);
    }
}

juce::Path EQGraph::buildSpectrumPath() const
{
    juce::Path p;
    if (plot.getWidth() < 2.0f)
        return p;

    const float binWidth = (float) displaySampleRate / (float) fftSize;
    const float bottom = plot.getBottom();
    bool started = false;

    for (float x = plot.getX(); x <= plot.getRight(); x += 2.0f)
    {
        const float freq = xToFreq (x);
        const float exact = freq / binWidth;
        const int i0 = juce::jlimit (1, (int) spectrumDb.size() - 2, (int) exact);
        const float frac = juce::jlimit (0.0f, 1.0f, exact - (float) i0);
        float db = spectrumDb[(size_t) i0] * (1.0f - frac) + spectrumDb[(size_t) i0 + 1] * frac;

        db += 3.0f * std::log2 (freq / 1000.0f); // kanteling: makkelijker te lezen bij stemmen

        // -84 dB onderaan, 0 dB bovenaan
        const float y = juce::jlimit (plot.getY(), bottom, juce::jmap (db, -84.0f, 0.0f, bottom, plot.getY()));

        if (! started)
        {
            p.startNewSubPath (x, bottom);
            started = true;
        }
        p.lineTo (x, y);
    }

    p.lineTo (plot.getRight(), bottom);
    p.closeSubPath();
    return p;
}

void EQGraph::rebuildCurves()
{
    totalCurve.clear();
    totalFill.clear();
    selectedCurve.clear();

    if (plot.getWidth() < 2.0f)
        return;

    std::array<VocalEQ::Stages, VocalEQ::numBands> stages;
    for (int b = 0; b < VocalEQ::numBands; ++b)
        if (settings[(size_t) b].on)
            stages[(size_t) b] = VocalEQ::makeStages (settings[(size_t) b], displaySampleRate);

    const bool showSelected = selected >= 0 && stages[(size_t) selected].count > 0;
    const int numPoints = juce::jmax (2, (int) plot.getWidth());
    const double nyquist = displaySampleRate * 0.5;

    for (int i = 0; i < numPoints; ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i / (float) (numPoints - 1);
        const double freq = juce::jmin ((double) xToFreq (x), nyquist);

        double totalDb = 0.0;
        double selectedDb = 0.0;

        for (int b = 0; b < VocalEQ::numBands; ++b)
        {
            const auto& st = stages[(size_t) b];
            if (st.count > 0)
            {
                const double db = juce::Decibels::gainToDecibels (st.getMagnitudeForFrequency (freq, displaySampleRate), -80.0);
                totalDb += db;
                if (b == selected)
                    selectedDb = db;
            }
        }

        const float yTotal = gainToY ((float) juce::jlimit (-60.0, 60.0, totalDb));
        const float ySel   = gainToY ((float) juce::jlimit (-60.0, 60.0, selectedDb));

        if (i == 0)
        {
            totalCurve.startNewSubPath (x, yTotal);
            if (showSelected) selectedCurve.startNewSubPath (x, ySel);
        }
        else
        {
            totalCurve.lineTo (x, yTotal);
            if (showSelected) selectedCurve.lineTo (x, ySel);
        }
    }

    // Vlak tussen de curve en de 0 dB-lijn
    totalFill = totalCurve;
    totalFill.lineTo (plot.getRight(), gainToY (0.0f));
    totalFill.lineTo (plot.getX(), gainToY (0.0f));
    totalFill.closeSubPath();

    if (showSelected)
    {
        selectedCurve.lineTo (plot.getRight(), gainToY (0.0f));
        selectedCurve.lineTo (plot.getX(), gainToY (0.0f));
        selectedCurve.closeSubPath();
    }
}

//==============================================================================
// Tekenen
//==============================================================================
juce::String EQGraph::freqText (float hz)
{
    return hz >= 1000.0f ? juce::String (hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + " kHz"
                         : juce::String (juce::roundToInt (hz)) + " Hz";
}

void EQGraph::drawGrid (juce::Graphics& g) const
{
    g.setFont (g.getCurrentFont().withHeight (10.5f));

    // Verticale lijnen: frequenties
    const float freqs[] { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f };
    for (auto f : freqs)
    {
        const float x = freqToX (f);
        g.setColour (RackColours::panelEdge);
        g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());

        const auto label = f >= 1000.0f ? juce::String (juce::roundToInt (f / 1000.0f)) + "k" : juce::String (juce::roundToInt (f));
        g.setColour (RackColours::textDim);
        g.drawText (label, juce::Rectangle<float> (x - 20.0f, plot.getBottom() + 2.0f, 40.0f, 14.0f),
                    juce::Justification::centred);
    }

    // Horizontale lijnen: dB
    for (float db = -eqMaxGainDb; db <= eqMaxGainDb + 0.1f; db += 6.0f)
    {
        const float y = gainToY (db);
        const bool zero = std::abs (db) < 0.01f;
        g.setColour (zero ? RackColours::textDim.withAlpha (0.6f) : RackColours::panelEdge);
        g.drawHorizontalLine (juce::roundToInt (y), plot.getX(), plot.getRight());

        g.setColour (RackColours::textDim);
        const auto label = (db > 0.0f ? "+" : "") + juce::String (juce::roundToInt (db));
        g.drawText (label, juce::Rectangle<float> (0.0f, y - 7.0f, plot.getX() - 5.0f, 14.0f),
                    juce::Justification::centredRight);
    }
}

void EQGraph::drawSoloShade (juce::Graphics& g, int band) const
{
    // Alles buiten het gebied dat je hoort donker maken, het gebied zelf licht in de bandkleur
    const auto& b = settings[(size_t) band];
    const float halfOct = VocalEQ::soloOctaves (b) * 0.5f;
    const float centre = juce::jlimit (minFreq, maxFreq, b.freq);
    const float x0 = juce::jlimit (plot.getX(), plot.getRight(), freqToX (centre / std::pow (2.0f, halfOct)));
    const float x1 = juce::jlimit (plot.getX(), plot.getRight(), freqToX (centre * std::pow (2.0f, halfOct)));
    const auto colour = bandColour (band);

    juce::Graphics::ScopedSaveState clip (g);
    g.reduceClipRegion (plot.toNearestInt());

    g.setColour (RackColours::background.withAlpha (0.6f));
    g.fillRect (juce::Rectangle<float> (plot.getX(), plot.getY(), x0 - plot.getX(), plot.getHeight()));
    g.fillRect (juce::Rectangle<float> (x1, plot.getY(), plot.getRight() - x1, plot.getHeight()));

    const auto area = juce::Rectangle<float> (x0, plot.getY(), x1 - x0, plot.getHeight());
    juce::ColourGradient glow (colour.withAlpha (0.0f), area.getX(), 0.0f, colour.withAlpha (0.0f), area.getRight(), 0.0f, false);
    glow.addColour (0.5, colour.withAlpha (0.14f));
    g.setGradientFill (glow);
    g.fillRect (area);

    g.setColour (colour.withAlpha (0.7f));
    g.drawVerticalLine (juce::roundToInt (x0), plot.getY(), plot.getBottom());
    g.drawVerticalLine (juce::roundToInt (x1), plot.getY(), plot.getBottom());

    // "SOLO"-label bovenaan het gebied
    g.setFont (g.getCurrentFont().withHeight (10.5f).boldened());
    const auto tag = juce::Rectangle<float> (40.0f, 16.0f).withCentre ({ (x0 + x1) * 0.5f, plot.getBottom() - 30.0f });
    g.setColour (colour);
    g.fillRoundedRectangle (tag, 8.0f);
    g.setColour (colour.getPerceivedBrightness() > 0.6f ? juce::Colour (0xff0b0b0c) : juce::Colours::white);
    g.drawText ("SOLO", tag, juce::Justification::centred);
}

void EQGraph::paint (juce::Graphics& g)
{
    g.setColour (RackColours::background);
    g.fillRoundedRectangle (plot.expanded (2.0f), 6.0f);

    drawGrid (g);

    // Spectrum-analyzer achter de curve
    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (plot.toNearestInt());
        const auto spectrum = buildSpectrumPath();
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillPath (spectrum);
        g.setColour (juce::Colours::white.withAlpha (0.22f));
        g.strokePath (spectrum, juce::PathStrokeType (1.0f));
    }

    const float alpha = eqEnabled ? 1.0f : 0.35f;

    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (plot.toNearestInt());

        if (! selectedCurve.isEmpty())
        {
            const auto c = bandColour (selected);
            g.setColour (c.withAlpha (0.18f * alpha));
            g.fillPath (selectedCurve);
            g.setColour (c.withAlpha (0.55f * alpha));
            g.strokePath (selectedCurve, juce::PathStrokeType (1.2f));
        }

        g.setColour (RackColours::eq.withAlpha (0.10f * alpha));
        g.fillPath (totalFill);
        g.setColour (RackColours::eq.withAlpha (alpha));
        g.strokePath (totalCurve, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    if (soloBand >= 0)
        drawSoloShade (g, soloBand);

    // Bolletjes
    g.setFont (g.getCurrentFont().withHeight (10.5f).boldened());

    for (int b = 0; b < VocalEQ::numBands; ++b)
    {
        const auto pos = nodePosition (b);
        const auto colour = bandColour (b);
        const bool on = settings[(size_t) b].on;
        const float r = (b == hovered || b == dragging) ? 9.5f : 8.0f;
        const auto circle = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (pos);

        if (on)
        {
            g.setColour (colour.withAlpha (alpha));
            g.fillEllipse (circle);
        }
        else
        {
            g.setColour (RackColours::background.withAlpha (0.85f));
            g.fillEllipse (circle);
            g.setColour (colour.withAlpha (0.55f));
            g.drawEllipse (circle.reduced (0.75f), 1.5f);
        }

        if (b == selected)
        {
            g.setColour (RackColours::text.withAlpha (0.9f));
            g.drawEllipse (circle.expanded (3.0f), 1.5f);
        }

        g.setColour (on ? juce::Colours::black.withAlpha (0.8f) : colour.withAlpha (0.8f));
        g.drawText (juce::String (b + 1), circle, juce::Justification::centred);
    }

    // Info over de actieve band (linksboven)
    const int info = dragging >= 0 ? dragging : (hovered >= 0 ? hovered : (soloBand >= 0 ? soloBand : selected));
    if (info >= 0)
    {
        const auto& b = settings[(size_t) info];
        juce::String text = juce::String (info + 1) + "  " + eqTypeNames[(int) b.type] + "   " + freqText (b.freq);
        if (VocalEQ::usesGain (b.type))
            text << "   " << (b.gainDb > 0.0f ? "+" : "") << juce::String (b.gainDb, 1) << " dB";
        text << "   Q " << juce::String (b.q, 2);
        if (! b.on)
            text << "   (uit)";
        if (info == soloBand)
            text << "   SOLO";

        g.setFont (g.getCurrentFont().withHeight (12.5f));
        auto box = juce::Rectangle<float> (plot.getX() + 6.0f, plot.getY() + 6.0f, 300.0f, 20.0f);
        g.setColour (RackColours::panel.withAlpha (0.85f));
        g.fillRoundedRectangle (box, 4.0f);
        g.setColour (bandColour (info));
        g.fillRoundedRectangle (box.removeFromLeft (3.0f), 1.5f);
        g.setColour (RackColours::text);
        g.drawText (text, box.reduced (6.0f, 0.0f), juce::Justification::centredLeft);
    }

    // Uitleg (rechtsonder)
    g.setFont (g.getCurrentFont().withHeight (10.5f));
    g.setColour (RackColours::textDim.withAlpha (0.8f));
    g.drawText ("slepen: freq/gain   shift+slepen: solo   scroll: Q   dubbelklik: aan/uit   rechtsklik: type",
                plot.reduced (6.0f, 4.0f), juce::Justification::bottomRight);
}

void EQGraph::resized()
{
    plot = getLocalBounds().toFloat()
               .withTrimmedLeft (30.0f)
               .withTrimmedRight (6.0f)
               .withTrimmedTop (4.0f)
               .withTrimmedBottom (18.0f);
    rebuildCurves();
}

//==============================================================================
// Muis
//==============================================================================
void EQGraph::setParam (juce::RangedAudioParameter* param, float realValue)
{
    param->setValueNotifyingHost (param->convertTo0to1 (realValue));
}

void EQGraph::setParamWithGesture (juce::RangedAudioParameter* param, float realValue)
{
    param->beginChangeGesture();
    setParam (param, realValue);
    param->endChangeGesture();
}

void EQGraph::mouseMove (const juce::MouseEvent& e)
{
    const int h = nodeAt (e.position);
    if (h != hovered)
    {
        hovered = h;
        setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void EQGraph::mouseExit (const juce::MouseEvent&)
{
    hovered = -1;
    setMouseCursor (juce::MouseCursor::NormalCursor);
    repaint();
}

void EQGraph::mouseDown (const juce::MouseEvent& e)
{
    const int b = nodeAt (e.position);
    if (b < 0)
        return;

    if (b != selected)
    {
        selected = b;
        rebuildCurves();
    }

    auto& bp = params[(size_t) b];

    // Rechtsklik: menu met filtertype, aan/uit en reset
    if (e.mods.isPopupMenu())
    {
        showBandMenu (b);
        return;
    }

    // Alt-klik: terug naar standaard
    if (e.mods.isAltDown())
    {
        resetBand (b);
        return;
    }

    // Shift: deze band solo zolang de muis ingedrukt is (slepen = frequenties afscannen)
    if (e.mods.isShiftDown())
    {
        soloHeld = true;
        soloBeforeHold = audioProcessor.getEqSolo();
        audioProcessor.setEqSolo (b);
        soloBand = b;
    }

    dragging = b;
    bp.on->beginChangeGesture();
    bp.freq->beginChangeGesture();
    bp.gain->beginChangeGesture();
    repaint();
}

void EQGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0)
        return;

    auto& bp = params[(size_t) dragging];

    if (! settings[(size_t) dragging].on)
        setParam (bp.on, 1.0f); // slepen zet een band automatisch aan

    setParam (bp.freq, juce::jlimit (minFreq, maxFreq, xToFreq (e.position.x)));

    if (VocalEQ::usesGain (settings[(size_t) dragging].type))
        setParam (bp.gain, juce::jlimit (-eqMaxGainDb, eqMaxGainDb, yToGain (e.position.y)));

    refresh();
}

void EQGraph::mouseUp (const juce::MouseEvent&)
{
    if (soloHeld)
    {
        soloHeld = false;
        audioProcessor.setEqSolo (soloBeforeHold);
        soloBand = soloBeforeHold;
    }

    if (dragging < 0)
        return;

    auto& bp = params[(size_t) dragging];
    bp.on->endChangeGesture();
    bp.freq->endChangeGesture();
    bp.gain->endChangeGesture();
    dragging = -1;
    repaint();
}

void EQGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int b = nodeAt (e.position);
    if (b < 0)
        return;

    setParamWithGesture (params[(size_t) b].on, settings[(size_t) b].on ? 0.0f : 1.0f);
    refresh();
}

void EQGraph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const int b = nodeAt (e.position);
    if (b < 0)
    {
        Component::mouseWheelMove (e, wheel); // niet boven een bolletje: normaal scrollen
        return;
    }

    const float delta = wheel.isReversed ? -wheel.deltaY : wheel.deltaY;
    const float newQ = juce::jlimit (0.1f, 10.0f, settings[(size_t) b].q * std::exp (delta * 1.5f));
    setParamWithGesture (params[(size_t) b].q, newQ);

    if (b != selected)
        selected = b;

    refresh();
    rebuildCurves();
    repaint();
}

void EQGraph::resetBand (int band)
{
    auto& bp = params[(size_t) band];
    for (auto* p : { bp.freq, bp.gain, bp.q, bp.type })
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }
    refresh();
}

void EQGraph::showBandMenu (int band)
{
    const auto& b = settings[(size_t) band];

    juce::PopupMenu menu;
    menu.addSectionHeader ("Band " + juce::String (band + 1));
    for (int t = 0; t < eqTypeNames.size(); ++t)
        menu.addItem (t + 1, eqTypeNames[t], true, (int) b.type == t);
    menu.addSeparator();
    menu.addItem (100, b.on ? "Band uit" : "Band aan");
    menu.addItem (102, "Solo (alleen deze band horen)", true, audioProcessor.getEqSolo() == band);
    menu.addItem (101, "Reset naar standaard");

    juce::Component::SafePointer<EQGraph> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                        [safe, band] (int result)
                        {
                            if (safe == nullptr || result == 0)
                                return;

                            auto& bp = safe->params[(size_t) band];

                            if (result >= 1 && result <= eqTypeNames.size())
                                setParamWithGesture (bp.type, (float) (result - 1));
                            else if (result == 100)
                                setParamWithGesture (bp.on, safe->settings[(size_t) band].on ? 0.0f : 1.0f);
                            else if (result == 101)
                                safe->resetBand (band);
                            else if (result == 102)
                                safe->audioProcessor.setEqSolo (safe->audioProcessor.getEqSolo() == band ? -1 : band);

                            safe->refresh();
                        });
}

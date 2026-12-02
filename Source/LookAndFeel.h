#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Donker thema met boog-knoppen en schuif-schakelaars.
namespace RackColours
{
    inline const juce::Colour background { 0xff121418 };
    inline const juce::Colour panel      { 0xff1c1f25 };
    inline const juce::Colour panelEdge  { 0xff2a2e36 };
    inline const juce::Colour track      { 0xff2e323b };
    inline const juce::Colour text       { 0xffe6e8ec };
    inline const juce::Colour textDim    { 0xff8d94a0 };

    inline const juce::Colour eq      { 0xff4fc3f7 };
    inline const juce::Colour deEss   { 0xffffb74d };
    inline const juce::Colour comp    { 0xffba68c8 };
    inline const juce::Colour delay   { 0xff81c784 };
    inline const juce::Colour reverb  { 0xff4db6ac };
    inline const juce::Colour saturation { 0xffff8a65 };
    inline const juce::Colour gate    { 0xff90a4ae };
    inline const juce::Colour doubler { 0xfff06292 };
    inline const juce::Colour io      { 0xffd0d4dc };
    inline const juce::Colour meter   { 0xffff7043 };
    inline const juce::Colour faceplate { 0xff24272d };

    // Kleuren per EQ-band, zelfde als op een SSL-achtige channel strip.
    // Gebruikt door de grafiek (bolletjes) én de knoppen, zodat ze altijd bij elkaar passen.
    inline juce::Colour eqBand (int band)
    {
        static const juce::Colour colours[] {
            juce::Colour (0xffd8d3c8), // 1 Low Cut    (HP)  - wit/grijs
            juce::Colour (0xffe8964a), // 2 Low Shelf  (LF)  - oranje
            juce::Colour (0xff4fc3e0), // 3 Bell 1     (LMF) - blauw
            juce::Colour (0xffb388ff), // 4 Bell 2     (MF)  - paars
            juce::Colour (0xff5ad17a), // 5 Bell 3     (HMF) - groen
            juce::Colour (0xffef5350), // 6 High Shelf (HF)  - rood
            juce::Colour (0xffd8d3c8)  // 7 High Cut   (LP)  - wit/grijs
        };
        return colours[juce::jlimit (0, 6, band)];
    }
}

class VocalRackLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VocalRackLookAndFeel()
    {
        using namespace juce;
        setColour (ResizableWindow::backgroundColourId, RackColours::background);
        setColour (Label::textColourId, RackColours::textDim);
        setColour (Slider::textBoxTextColourId, RackColours::text);
        setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
        setColour (Slider::textBoxHighlightColourId, RackColours::track);
        setColour (ComboBox::backgroundColourId, RackColours::track);
        setColour (ComboBox::outlineColourId, RackColours::panelEdge);
        setColour (ComboBox::textColourId, RackColours::text);
        setColour (ComboBox::arrowColourId, RackColours::textDim);
        setColour (PopupMenu::backgroundColourId, RackColours::panel);
        setColour (PopupMenu::textColourId, RackColours::text);
        setColour (PopupMenu::highlightedBackgroundColourId, RackColours::track);
        setColour (TextEditor::backgroundColourId, RackColours::track);
        setColour (TextEditor::textColourId, RackColours::text);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) override
    {
        using namespace juce;

        if ((bool) slider.getProperties().getWithDefault ("hardware", false))
        {
            drawHardwareKnob (g, Rectangle<int> (x, y, width, height).toFloat(), sliderPos,
                              rotaryStartAngle, rotaryEndAngle, slider.findColour (Slider::rotarySliderFillColourId));
            return;
        }

        auto bounds = Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX(), cy = bounds.getCentreY();
        const float lineW = jmax (2.5f, radius * 0.13f);
        const float arcRadius = radius - lineW * 0.5f;
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const auto accent = slider.findColour (Slider::rotarySliderFillColourId);
        const PathStrokeType stroke (lineW, PathStrokeType::curved, PathStrokeType::rounded);

        // Achtergrond-boog
        Path bgArc;
        bgArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (RackColours::track);
        g.strokePath (bgArc, stroke);

        // Waarde-boog
        Path valueArc;
        valueArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (accent);
        g.strokePath (valueArc, stroke);

        // Knop
        const float knobR = arcRadius - lineW * 1.3f;
        if (knobR > 2.0f)
        {
            g.setColour (RackColours::panelEdge);
            g.fillEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

            Path pointer;
            pointer.addRoundedRectangle (-1.5f, -knobR + 2.0f, 3.0f, knobR * 0.55f, 1.5f);
            g.setColour (RackColours::text);
            g.fillPath (pointer, AffineTransform::rotation (angle).translated (cx, cy));
        }
    }

    // Verticale fader zoals in Parametric EQ 2: groef, streepjes, gekleurde vulling vanaf 0 dB en een schuifknop
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        using namespace juce;

        if (style != Slider::LinearVertical || ! (bool) slider.getProperties().getWithDefault ("fader", false))
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
            return;
        }

        const auto bounds = Rectangle<int> (x, y, width, height).toFloat();
        const auto colour = slider.findColour (Slider::trackColourId);
        const float cx = bounds.getCentreX();

        // Streepjes links en rechts (elke 6 dB bij een dB-schaal)
        g.setColour (RackColours::textDim.withAlpha (0.45f));
        const int numTicks = 9;
        for (int i = 0; i < numTicks; ++i)
        {
            const float ty = bounds.getY() + bounds.getHeight() * (float) i / (float) (numTicks - 1);
            const float len = (i == 0 || i == numTicks - 1 || i == numTicks / 2) ? 9.0f : 5.0f;
            g.drawHorizontalLine (roundToInt (ty), cx - 9.0f - len, cx - 9.0f);
            g.drawHorizontalLine (roundToInt (ty), cx + 9.0f, cx + 9.0f + len);
        }

        // Groef
        const auto groove = Rectangle<float> (6.0f, bounds.getHeight()).withCentre (bounds.getCentre());
        g.setColour (RackColours::background);
        g.fillRoundedRectangle (groove, 3.0f);

        // Vulling: bij een bereik rond 0 (dB) vanaf het midden, anders vanaf onder
        const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
        const float zeroY = bipolar ? slider.getPositionOfValue (0.0) : bounds.getBottom();
        const float top = jmin (zeroY, sliderPos), bottom = jmax (zeroY, sliderPos);
        g.setColour (colour.withAlpha (slider.isEnabled() ? 0.9f : 0.3f));
        g.fillRoundedRectangle (Rectangle<float> (groove.getX() + 1.0f, top, groove.getWidth() - 2.0f, bottom - top), 2.0f);

        // Schuifknop
        const auto thumb = Rectangle<float> (jmin (34.0f, bounds.getWidth() - 4.0f), 14.0f).withCentre ({ cx, sliderPos });
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (thumb.translated (0.0f, 1.5f), 3.0f);
        g.setGradientFill (ColourGradient (Colour (0xff5a626c), cx, thumb.getY(), Colour (0xff2e343b), cx, thumb.getBottom(), false));
        g.fillRoundedRectangle (thumb, 3.0f);
        g.setColour (colour);
        g.fillRect (thumb.withSizeKeepingCentre (thumb.getWidth() - 8.0f, 2.0f));
    }

    // Iets kleiner lettertype voor de waardes onder de knoppen, en inkrimpen i.p.v. afkappen
    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (slider);
        l->setFont (l->getFont().withHeight (12.5f));
        l->setMinimumHorizontalScale (0.7f);
        return l;
    }

    // Hardware-knop: gekleurde dop, witte streep en stipjes eromheen (channel strip-stijl)
    static void drawHardwareKnob (juce::Graphics& g, juce::Rectangle<float> area, float sliderPos,
                                  float startAngle, float endAngle, juce::Colour colour)
    {
        using namespace juce;

        const float size = jmin (area.getWidth(), area.getHeight());
        const auto centre = area.getCentre();
        const float outer = size * 0.5f - 1.0f;
        const float knobR = outer * 0.70f;
        const float angle = startAngle + sliderPos * (endAngle - startAngle);

        // Stipjes langs de schaal
        g.setColour (RackColours::textDim.withAlpha (0.8f));
        const int numDots = 11;
        for (int i = 0; i < numDots; ++i)
        {
            const float a = startAngle + (endAngle - startAngle) * (float) i / (float) (numDots - 1);
            const float r = outer - 2.0f;
            const float dx = std::sin (a) * r, dy = -std::cos (a) * r;
            const float d = (i == 0 || i == numDots - 1 || i == numDots / 2) ? 3.0f : 2.0f;
            g.fillEllipse (centre.x + dx - d * 0.5f, centre.y + dy - d * 0.5f, d, d);
        }

        // Schaduw / rand
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillEllipse (Rectangle<float> ((knobR + 3.0f) * 2.0f, (knobR + 3.0f) * 2.0f).withCentre (centre.translated (0.0f, 1.5f)));
        g.setColour (Colour (0xff141518));
        g.fillEllipse (Rectangle<float> ((knobR + 2.0f) * 2.0f, (knobR + 2.0f) * 2.0f).withCentre (centre));

        // Gekleurde dop met licht verloop
        const auto cap = Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (centre);
        g.setGradientFill (ColourGradient (colour.brighter (0.35f), centre.x, cap.getY(),
                                           colour.darker (0.45f), centre.x, cap.getBottom(), false));
        g.fillEllipse (cap);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.drawEllipse (cap.reduced (0.5f), 1.0f);

        // Witte streep
        Path pointer;
        pointer.addRoundedRectangle (-1.6f, -knobR + 1.5f, 3.2f, knobR * 0.62f, 1.6f);
        g.setColour (Colours::white.withAlpha (0.95f));
        g.fillPath (pointer, AffineTransform::rotation (angle).translated (centre.x, centre.y));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool) override
    {
        using namespace juce;

        const auto bounds = button.getLocalBounds().toFloat();
        const float h = jmin (bounds.getHeight() - 2.0f, 20.0f);
        const auto pill = Rectangle<float> (h * 1.9f, h).withCentre (bounds.getCentre());
        const bool on = button.getToggleState();
        const auto accent = button.findColour (ToggleButton::tickColourId);

        g.setColour (on ? accent : RackColours::track);
        g.fillRoundedRectangle (pill, h * 0.5f);

        auto inner = pill.reduced (2.5f);
        const float d = inner.getHeight();
        const auto dot = on ? inner.removeFromRight (d) : inner.removeFromLeft (d);
        g.setColour (Colours::white.withAlpha (highlighted ? 1.0f : 0.88f));
        g.fillEllipse (dot);
    }
};

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Thema: zwart met wit, rood en goud.
namespace RackColours
{
    inline const juce::Colour background { 0xff0b0b0c };
    inline const juce::Colour panel      { 0xff171718 };
    inline const juce::Colour panelEdge  { 0xff2c2c2e };
    inline const juce::Colour track      { 0xff2a2a2c };
    inline const juce::Colour text       { 0xfff5f5f5 };
    inline const juce::Colour textDim    { 0xffa6a6aa };

    inline const juce::Colour gold  { 0xffd4af37 };
    inline const juce::Colour red   { 0xffd7263d };
    inline const juce::Colour white { 0xffeeeeee };

    inline const juce::Colour eq      { 0xffd4af37 }; // gold
    inline const juce::Colour comp    { 0xffd7263d }; // red
    inline const juce::Colour gate    { 0xffeeeeee }; // white
    inline const juce::Colour deEss   { 0xffd4af37 }; // gold
    inline const juce::Colour saturation { 0xffd7263d }; // red
    inline const juce::Colour doubler { 0xffeeeeee }; // white
    inline const juce::Colour delay   { 0xffd4af37 }; // gold
    inline const juce::Colour reverb  { 0xffd7263d }; // red
    inline const juce::Colour io      { 0xffeeeeee };
    inline const juce::Colour meter   { 0xffd7263d }; // red
    inline const juce::Colour faceplate { 0xff1c1c1e };

    // Ronde, speelse letter voor titels (Arial Rounded op de Mac)
    inline juce::Font titleFont (float height)
    {
       #if JUCE_MAC
        return juce::Font (juce::FontOptions ("Arial Rounded MT Bold", height, juce::Font::plain));
       #else
        return juce::Font (juce::FontOptions (height, juce::Font::bold));
       #endif
    }

    // Kleuren per EQ-band, zelfde als op een SSL-achtige channel strip.
    // Gebruikt door de grafiek (bolletjes) én de knoppen, zodat ze altijd bij elkaar passen.
    inline juce::Colour eqBand (int band)
    {
        static const juce::Colour colours[] {
            juce::Colour (0xffbdbdc2), // 1 Low Cut    (HP)  - zilver
            juce::Colour (0xffd4af37), // 2 Low Shelf  (LF)  - goud
            juce::Colour (0xffd7263d), // 3 Bell 1     (LMF) - rood
            juce::Colour (0xfff5f5f5), // 4 Bell 2     (MF)  - wit
            juce::Colour (0xfff0d27a), // 5 Bell 3     (HMF) - licht goud
            juce::Colour (0xffff5468), // 6 High Shelf (HF)  - licht rood
            juce::Colour (0xffbdbdc2)  // 7 High Cut   (LP)  - zilver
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

        // Snoepknop: dikke gloeiende boog (vanuit 0 bij gain-knoppen) en een glanzende gekleurde dop
        auto bounds = Rectangle<int> (x, y, width, height).toFloat().reduced (3.0f);
        const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX(), cy = bounds.getCentreY();
        const float lineW = jmax (3.0f, radius * 0.16f);
        const float arcRadius = radius - lineW * 0.5f - 1.0f;
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const auto accent = slider.findColour (Slider::rotarySliderFillColourId);
        const bool enabled = slider.isEnabled();

        // Bij een bereik rond 0 (bijv. -12..+12 dB) loopt de boog vanuit het midden
        const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
        const float zeroAngle = bipolar ? rotaryStartAngle + (float) slider.valueToProportionOfLength (0.0) * (rotaryEndAngle - rotaryStartAngle)
                                        : rotaryStartAngle;

        const auto c = enabled ? accent : accent.withSaturation (0.15f).withMultipliedBrightness (0.6f);

        // Dikke, zachte groef
        Path groove;
        groove.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (RackColours::track);
        g.strokePath (groove, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

        // Nulpunt bij gain-knoppen: klein wit stipje
        if (bipolar)
        {
            const float r = radius + 0.5f;
            g.setColour (Colours::white.withAlpha (0.55f));
            g.fillEllipse (cx + std::sin (zeroAngle) * r - 1.5f, cy - std::cos (zeroAngle) * r - 1.5f, 3.0f, 3.0f);
        }

        // Waardeboog met gloed en een lichtere kop
        if (std::abs (angle - zeroAngle) > 0.001f)
        {
            Path valueArc;
            valueArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, jmin (zeroAngle, angle), jmax (zeroAngle, angle), true);
            g.setColour (c.withAlpha (0.22f));
            g.strokePath (valueArc, PathStrokeType (lineW * 2.4f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour (c);
            g.strokePath (valueArc, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));
        }

        // Snoepje: gekleurde dop met glans
        const float knobR = arcRadius - lineW * 1.25f;
        if (knobR > 3.0f)
        {
            const auto cap = Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre ({ cx, cy });

            // zachte gekleurde schaduw
            g.setColour (c.withAlpha (0.25f));
            g.fillEllipse (cap.expanded (2.0f).translated (0.0f, 2.0f));
            g.setColour (Colours::black.withAlpha (0.35f));
            g.fillEllipse (cap.translated (0.0f, 1.5f));

            // radiaal verloop: licht linksboven, donkerder rechtsonder
            ColourGradient fill (c.brighter (0.55f), cx - knobR * 0.45f, cy - knobR * 0.55f,
                                 c.darker (0.35f), cx + knobR * 0.7f, cy + knobR * 0.9f, true);
            g.setGradientFill (fill);
            g.fillEllipse (cap);

            // glans-vlekje
            const auto shine = Rectangle<float> (knobR * 1.1f, knobR * 0.62f).withCentre ({ cx - knobR * 0.18f, cy - knobR * 0.45f });
            g.setGradientFill (ColourGradient (Colours::white.withAlpha (enabled ? 0.55f : 0.2f), shine.getCentreX(), shine.getY(),
                                               Colours::white.withAlpha (0.0f), shine.getCentreX(), shine.getBottom(), false));
            g.fillEllipse (shine);

            g.setColour (Colours::white.withAlpha (0.25f));
            g.drawEllipse (cap.reduced (0.5f), 1.0f);

            // Witte, ronde wijzer
            const float r0 = knobR * 0.25f, r1 = knobR * 0.78f;
            const float pw = jmax (2.4f, knobR * 0.17f);
            g.setColour (Colours::black.withAlpha (0.2f));
            g.drawLine (cx + std::sin (angle) * r0, cy - std::cos (angle) * r0 + 1.0f,
                        cx + std::sin (angle) * r1, cy - std::cos (angle) * r1 + 1.0f, pw);
            Path pointer;
            pointer.startNewSubPath (cx + std::sin (angle) * r0, cy - std::cos (angle) * r0);
            pointer.lineTo (cx + std::sin (angle) * r1, cy - std::cos (angle) * r1);
            g.setColour (Colours::white.withAlpha (enabled ? 0.97f : 0.5f));
            g.strokePath (pointer, PathStrokeType (pw, PathStrokeType::curved, PathStrokeType::rounded));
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
        const auto groove = Rectangle<float> (8.0f, bounds.getHeight()).withCentre (bounds.getCentre());
        g.setColour (RackColours::track);
        g.fillRoundedRectangle (groove, 4.0f);

        // Vulling: bij een bereik rond 0 (dB) vanaf het midden, anders vanaf onder
        const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
        const float zeroY = bipolar ? slider.getPositionOfValue (0.0) : bounds.getBottom();
        const float top = jmin (zeroY, sliderPos), bottom = jmax (zeroY, sliderPos);
        const auto fill = Rectangle<float> (groove.getX(), top, groove.getWidth(), bottom - top);
        g.setColour (colour.withAlpha (slider.isEnabled() ? 0.25f : 0.1f));
        g.fillRoundedRectangle (fill.expanded (3.0f, 0.0f), 6.0f);
        g.setColour (colour.withAlpha (slider.isEnabled() ? 1.0f : 0.3f));
        g.fillRoundedRectangle (fill, 4.0f);

        // Schuifknop: gekleurde pil met glans
        const auto thumb = Rectangle<float> (jmin (34.0f, bounds.getWidth() - 4.0f), 16.0f).withCentre ({ cx, sliderPos });
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (thumb.translated (0.0f, 2.0f), 8.0f);
        g.setGradientFill (ColourGradient (colour.brighter (0.5f), cx, thumb.getY(), colour.darker (0.3f), cx, thumb.getBottom(), false));
        g.fillRoundedRectangle (thumb, 8.0f);
        g.setColour (Colours::white.withAlpha (0.35f));
        g.fillRoundedRectangle (thumb.reduced (4.0f, 3.0f).removeFromTop (3.0f), 1.5f);
        g.setColour (Colours::white.withAlpha (0.95f));
        g.fillRoundedRectangle (thumb.withSizeKeepingCentre (thumb.getWidth() - 12.0f, 2.5f), 1.25f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                               bool highlighted, bool down) override
    {
        using namespace juce;
        auto b = button.getLocalBounds().toFloat().reduced (0.5f);
        auto base = backgroundColour;
        if (highlighted) base = base.brighter (0.12f);
        if (down)        base = base.darker (0.12f);

        // Pil-vorm; aan elkaar geplakte knoppen (zoals A/B) houden rechte binnenranden
        Path p;
        const float c = b.getHeight() * 0.5f;
        p.addRoundedRectangle (b.getX(), b.getY(), b.getWidth(), b.getHeight(), c, c,
                               ! button.isConnectedOnLeft()  && ! button.isConnectedOnTop(),
                               ! button.isConnectedOnRight() && ! button.isConnectedOnTop(),
                               ! button.isConnectedOnLeft()  && ! button.isConnectedOnBottom(),
                               ! button.isConnectedOnRight() && ! button.isConnectedOnBottom());

        g.setGradientFill (ColourGradient (base.brighter (0.15f), 0.0f, b.getY(), base.darker (0.15f), 0.0f, b.getBottom(), false));
        g.fillPath (p);
        g.setColour (Colours::white.withAlpha (highlighted ? 0.22f : 0.1f));
        g.strokePath (p, PathStrokeType (1.0f));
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
        const float h = jmin (bounds.getHeight() - 2.0f, 20.0f, (bounds.getWidth() - 2.0f) / 1.9f); // past ook in smalle vakjes
        const auto pill = Rectangle<float> (h * 1.9f, h).withCentre (bounds.getCentre());
        const bool on = button.getToggleState();
        const auto accent = button.findColour (ToggleButton::tickColourId);

        if (on)
        {
            g.setColour (accent.withAlpha (0.22f));
            g.fillRoundedRectangle (pill.expanded (2.5f), h * 0.5f + 2.5f);
        }
        g.setGradientFill (on ? ColourGradient (accent.brighter (0.15f), 0.0f, pill.getY(), accent.darker (0.2f), 0.0f, pill.getBottom(), false)
                              : ColourGradient (RackColours::background, 0.0f, pill.getY(), RackColours::track, 0.0f, pill.getBottom(), false));
        g.fillRoundedRectangle (pill, h * 0.5f);
        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawRoundedRectangle (pill.reduced (0.5f), h * 0.5f, 1.0f);

        auto inner = pill.reduced (2.5f);
        const float d = inner.getHeight();
        const auto dot = on ? inner.removeFromRight (d) : inner.removeFromLeft (d);
        g.setColour (Colours::white.withAlpha (highlighted ? 1.0f : 0.88f));
        g.fillEllipse (dot);
    }
};

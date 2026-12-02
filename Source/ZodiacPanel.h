#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include "BinaryData.h"

// Rack-oor met Chinees sterrenbeeld (eigen artwork, zie de map art/):
//   links de Ox (牛), rechts de Draak (龍).
// Het SVG-plaatje wordt meegeschaald; het karakter in het gouden zegel en de jaartallen
// tekent de plugin zelf, zodat ze altijd scherp zijn.
class ZodiacPanel : public juce::Component
{
public:
    enum class Animal { ox, dragon };

    explicit ZodiacPanel (Animal a) : animal (a)
    {
        const bool isOx = animal == Animal::ox;
        drawable = juce::Drawable::createFromImageData (isOx ? BinaryData::ox_svg : BinaryData::dragon_svg,
                                                        (size_t) (isOx ? BinaryData::ox_svgSize : BinaryData::dragon_svgSize));
        setInterceptsMouseClicks (false, false);
        setBufferedToImage (true); // veel paden: één keer tekenen en bewaren
        setTitle (isOx ? "Ox" : "Draak");
    }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        if (drawable != nullptr)
            drawable->drawWithin (g, bounds, juce::RectanglePlacement::stretchToFit, 1.0f);

        // Het zegel staat in de SVG op (44, 842, 72, 72) van een 160 x 980 ontwerp
        const float sx = bounds.getWidth() / 160.0f;
        const float sy = bounds.getHeight() / 980.0f;
        const auto seal = juce::Rectangle<float> (44.0f * sx, 842.0f * sy, 72.0f * sx, 72.0f * sy);

        const bool isOx = animal == Animal::ox;
        const juce::String character = isOx ? juce::String (juce::CharPointer_UTF8 ("\xe7\x89\x9b"))   // 牛
                                            : juce::String (juce::CharPointer_UTF8 ("\xe9\xbe\x8d"));  // 龍

        // Licht schaduwrandje + goud karakter
        g.setFont (juce::FontOptions (chineseFontName(), seal.getHeight() * 0.74f, juce::Font::bold));
        g.setColour (juce::Colour (0xff3a0608).withAlpha (0.8f));
        g.drawText (character, seal.translated (1.5f * sx, 1.5f * sy), juce::Justification::centred);
        g.setColour (juce::Colour (0xfff6d58e));
        g.drawText (character, seal, juce::Justification::centred);

        // Naam en jaartallen onder het zegel
        const auto label = juce::Rectangle<float> (12.0f * sx, 916.0f * sy, 136.0f * sx, 18.0f * sy);
        g.setFont (juce::FontOptions (11.5f * sy).withStyle ("Bold"));
        g.setColour (juce::Colour (0xffe8b75a));
        g.drawText (isOx ? "OX  2009 / 2021 / 2033" : "DRAGON  2000 / 2012 / 2024",
                    label, juce::Justification::centred);
    }

private:
    static juce::String chineseFontName()
    {
       #if JUCE_MAC
        return "PingFang SC";
       #elif JUCE_WINDOWS
        return "Microsoft YaHei";
       #else
        return juce::Font::getDefaultSansSerifFontName();
       #endif
    }

    Animal animal;
    std::unique_ptr<juce::Drawable> drawable;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZodiacPanel)
};

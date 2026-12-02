#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

#include "Presets.h"

// Presets opslaan en laden als bestanden.
//
//   Hele rack:  <map>/<naam>.vrpreset
//   Per module: <map>/<Module>/<naam>.vrmod      (Gate, EQ, De-Esser, Multiband, Saturation, Doubler, Delay, Reverb)
//
// <map> = Mac:     ~/Library/Application Support/VocalRack/Presets
//         Windows: %APPDATA%\VocalRack\Presets
//
// Een bestand is XML met de echte waardes (Hz, dB, %, ...). Bij laden gaan eerst alle
// betrokken knoppen naar standaard, daarna worden de opgeslagen waardes gezet.
// Onbekende parameters worden overgeslagen, zodat oude presets blijven werken.
class PresetManager
{
public:
    // Een module = een groep parameters met hetzelfde voorvoegsel in de ID
    struct Module
    {
        juce::String name;   // getoond in menu's en gebruikt als mapnaam
        juce::String prefix; // "" = hele rack
    };

    static const std::vector<Module>& modules()
    {
        static const std::vector<Module> list {
            { "Gate",       "gt"  },
            { "EQ",         "eq"  },
            { "De-Esser",   "de"  },
            { "Multiband",  "mb"  },
            { "Saturation", "sat" },
            { "Doubler",    "db"  },
            { "Delay",      "dl"  },
            { "Reverb",     "rv"  },
        };
        return list;
    }

    static Module fullRack() { return { "Vocal Rack", "" }; }

    explicit PresetManager (juce::AudioProcessorValueTreeState& state) : apvts (state) {}

    static juce::File rootFolder()
    {
       #if JUCE_MAC
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Application Support/VocalRack/Presets");
       #else
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("VocalRack/Presets");
       #endif
    }

    static juce::File folderFor (const Module& m)
    {
        return m.prefix.isEmpty() ? rootFolder() : rootFolder().getChildFile (m.name);
    }

    static juce::String extensionFor (const Module& m) { return m.prefix.isEmpty() ? ".vrpreset" : ".vrmod"; }

    // Eigen presets in de map, op naam gesorteerd
    static juce::Array<juce::File> userPresets (const Module& m)
    {
        auto folder = folderFor (m);
        folder.createDirectory();
        auto files = folder.findChildFiles (juce::File::findFiles, false, "*" + extensionFor (m));
        files.sort();
        return files;
    }

    // ---------- Opslaan ----------
    bool save (const Module& m, juce::File file) const
    {
        if (! file.hasFileExtension (extensionFor (m)))
            file = file.withFileExtension (extensionFor (m));

        juce::XmlElement root ("VocalRackPreset");
        root.setAttribute ("version", 1);
        root.setAttribute ("module", m.prefix);
        root.setAttribute ("name", file.getFileNameWithoutExtension());

        for (auto* p : parametersOf (m))
        {
            auto* e = root.createNewChildElement ("Param");
            e->setAttribute ("id", p->getParameterID());
            e->setAttribute ("value", (double) p->convertFrom0to1 (p->getValue()));
        }

        file.getParentDirectory().createDirectory();
        return root.writeTo (file);
    }

    // ---------- Laden ----------
    bool load (const Module& m, const juce::File& file)
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || ! xml->hasTagName ("VocalRackPreset"))
            return false;

        std::vector<Presets::Value> values;
        for (auto* e : xml->getChildWithTagNameIterator ("Param"))
        {
            const auto id = e->getStringAttribute ("id");
            if (id.startsWith (m.prefix)) // een modulepreset raakt nooit andere modules
                values.push_back ({ id, (float) e->getDoubleAttribute ("value") });
        }

        apply (m, values);
        return true;
    }

    // Waardes toepassen: eerst de module (of alles) naar standaard, dan de waardes
    void apply (const Module& m, const std::vector<Presets::Value>& values)
    {
        for (auto* p : parametersOf (m))
            setNormalised (p, p->getDefaultValue());

        for (auto& v : values)
            if (auto* p = apvts.getParameter (v.id))
                if (p->getParameterID().startsWith (m.prefix))
                    setNormalised (p, p->convertTo0to1 (v.value));
    }

private:
    std::vector<juce::RangedAudioParameter*> parametersOf (const Module& m) const
    {
        std::vector<juce::RangedAudioParameter*> result;
        for (auto* param : apvts.processor.getParameters())
            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (param))
                if (p->getParameterID().startsWith (m.prefix))
                    result.push_back (p);
        return result;
    }

    static void setNormalised (juce::RangedAudioParameter* p, float normalised)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (normalised);
        p->endChangeGesture();
    }

    juce::AudioProcessorValueTreeState& apvts;
};

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "Parameters.h"
#include "SpectrumFifo.h"
#include <atomic>
#include "DSP/VocalEQ.h"
#include "DSP/DeEsser.h"
#include "DSP/MultibandCompressor.h"
#include "DSP/StereoDelay.h"
#include "DSP/VocalReverb.h"
#include "DSP/Saturator.h"
#include "DSP/NoiseGate.h"
#include "DSP/Doubler.h"

// Signaalketen: Input -> Gate -> EQ -> De-esser -> Multiband comp -> Saturatie -> Doubler -> Delay -> Reverb -> Output
class VocalRackAudioProcessor : public juce::AudioProcessor
{
public:
    VocalRackAudioProcessor();
    ~VocalRackAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Voor de meters in de UI
    float getDeEssReduction() const { return deEsser.getGainReductionDb(); }
    float getGateReduction() const { return gate.getReductionDb(); }
    float getBandReduction (int band) const { return multiband.getGainReductionDb (band); }

    // Voor de EQ-grafiek
    VocalEQ::Settings getEqSettings() const;
    bool isEqOn() const { return isOn (ParamIDs::eqOn); }

    // EQ band solo: -1 = uit, 0..6 = alleen die band horen. Geen parameter, dus niet in presets/automation.
    void setEqSolo (int band) { eqSoloBand.store (juce::jlimit (-1, VocalEQ::numBands - 1, band)); }
    int getEqSolo() const { return eqSoloBand.load(); }

    // Spectrum-analyzer: audio na de EQ, uitgelezen door de grafiek
    SpectrumFifo spectrumFifo;

    // In/Out-meters: hoogste piek sinds de vorige keer uitlezen
    float takeInputPeak()  { return inputPeak.exchange (0.0f); }
    float takeOutputPeak() { return outputPeak.exchange (0.0f); }

    // Auto-gain: hoeveel dB de rack nu bijstelt om even luid te blijven als de input
    float getAutoGainDb() const { return autoGainDb.load(); }

    // Presets en A/B (aanroepen vanuit de UI)
    void applyFactoryPreset (int index);
    void switchABSlot (int slot);   // 0 = A, 1 = B
    int getABSlot() const { return abSlot; }
    void copyToOtherSlot();         // huidige instellingen naar de andere slot

private:
    float value (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    bool isOn (const juce::String& id) const { return value (id) > 0.5f; }
    double getHostBpm() const;

    VocalEQ eq;
    EQBandSolo eqSolo;
    std::atomic<int> eqSoloBand { -1 };
    DeEsser deEsser;
    MultibandCompressor multiband;
    Saturator saturator;
    NoiseGate gate;
    Doubler doubler;
    StereoDelay delay;
    VocalReverb reverb;

    juce::SmoothedValue<float> inputGain, outputGain;
    juce::SmoothedValue<float> polarity;    // +1 of -1, kort overvloeien zodat de phase flip niet klikt
    juce::SmoothedValue<float> autoGain;    // lineaire gain van de auto-gain
    double inEnergy = 0.0, outEnergy = 0.0; // langzaam gemiddelde luidheid van input en output
    std::atomic<float> autoGainDb { 0.0f };
    void updateAutoGain (double inMeanSquare, double outMeanSquare, int numSamples, bool freeze);
    static double meanSquare (const juce::AudioBuffer<float>&, int numChannels, int numSamples);
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f };
    juce::ValueTree abSlots[2];
    int abSlot = 0;
    bool delayWasOn = true, reverbWasOn = true, satWasOn = false, eqWasOn = true, gateWasOn = false, doublerWasOn = false;

    // A/B-slots worden met het project opgeslagen, als kind van de state
    static constexpr const char* abTag = "AB_SLOTS";
    juce::ValueTree stripAB (juce::ValueTree state) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalRackAudioProcessor)
};

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
    // Piek bewaren tot de UI hem uitleest (alleen omhoog)
    void storePeak (std::atomic<float>& target, float peak)
    {
        float current = target.load();
        while (peak > current && ! target.compare_exchange_weak (current, peak)) {}
    }
}

static_assert (VocalEQ::numBands == ParamIDs::eqNumBands, "EQ-banden in DSP en parameters moeten gelijk zijn");

VocalRackAudioProcessor::VocalRackAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
}

bool VocalRackAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    // Mono in -> stereo out mag ook (handig voor een mono vocal-opname)
    const auto in = layouts.getMainInputChannelSet();
    return in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

void VocalRackAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels = (juce::uint32) juce::jmax (1, getTotalNumOutputChannels());

    eq.prepare (spec);
    deEsser.prepare (spec);
    multiband.prepare (spec);
    saturator.prepare (spec);
    gate.prepare (sampleRate);
    doubler.prepare (spec);
    delay.prepare (spec);
    reverb.prepare (spec);

    inputGain.reset (sampleRate, 0.05);
    outputGain.reset (sampleRate, 0.05);
    inputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (value (ParamIDs::inGain)));
    outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (value (ParamIDs::outGain)));
}

VocalEQ::Settings VocalRackAudioProcessor::getEqSettings() const
{
    VocalEQ::Settings s;
    for (int b = 0; b < VocalEQ::numBands; ++b)
    {
        auto& band = s[(size_t) b];
        band.on     = isOn  (ParamIDs::eqBand (b, ParamIDs::sOn));
        band.type   = VocalEQ::typeFromIndex (juce::roundToInt (value (ParamIDs::eqBand (b, ParamIDs::sType))));
        band.freq   = value (ParamIDs::eqBand (b, ParamIDs::sFreq));
        band.gainDb = value (ParamIDs::eqBand (b, ParamIDs::sGain));
        band.q      = value (ParamIDs::eqBand (b, ParamIDs::sQ));
    }
    return s;
}

double VocalRackAudioProcessor::getHostBpm() const
{
    if (auto* playHead = getPlayHead())
        if (auto position = playHead->getPosition())
            if (auto bpm = position->getBpm())
                if (*bpm > 1.0)
                    return *bpm;

    return 120.0;
}

void VocalRackAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    // Mono in -> stereo out: linkerkanaal naar rechts kopiëren
    if (numIn == 1 && numOut == 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);
    else
        for (int ch = numIn; ch < numOut; ++ch)
            buffer.clear (ch, 0, numSamples);

    // ---------- Input gain ----------
    inputGain.setTargetValue (juce::Decibels::decibelsToGain (value (ParamIDs::inGain)));
    inputGain.applyGain (buffer, numSamples);
    storePeak (inputPeak, buffer.getMagnitude (0, numSamples));

    // ---------- Noise gate ----------
    const bool gateOn = isOn (ParamIDs::gtOn);
    if (gateOn)
    {
        if (! gateWasOn)
            gate.reset();

        gate.setParameters (value (ParamIDs::gtThresh), value (ParamIDs::gtRange), value (ParamIDs::gtRelease));
        gate.process (buffer);
    }
    else
    {
        gate.clearMeter();
    }
    gateWasOn = gateOn;

    // ---------- EQ ----------
    const bool eqOn = isOn (ParamIDs::eqOn);
    if (eqOn)
    {
        if (! eqWasOn)
            eq.reset(); // geen oude filterstaat (klik) als je de EQ weer aanzet

        eq.setSettings (getEqSettings());

        juce::dsp::AudioBlock<float> block (buffer);
        eq.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    eqWasOn = eqOn;

    // Voor de spectrum-analyzer in de EQ-grafiek (na de EQ)
    spectrumFifo.push (buffer);

    // ---------- De-esser ----------
    if (isOn (ParamIDs::deOn))
    {
        deEsser.setParameters (value (ParamIDs::deFreq), value (ParamIDs::deThresh),
                               value (ParamIDs::deRange), isOn (ParamIDs::deListen));
        deEsser.process (buffer);

        // In Listen-modus hoor je alleen de sisklanken: de rest van de keten overslaan
        if (isOn (ParamIDs::deListen))
        {
            multiband.clearMeters();
            outputGain.setTargetValue (juce::Decibels::decibelsToGain (value (ParamIDs::outGain)));
            outputGain.applyGain (buffer, numSamples);
            storePeak (outputPeak, buffer.getMagnitude (0, numSamples));
            return;
        }
    }
    else
    {
        deEsser.clearMeter();
    }

    // ---------- Multiband compressor ----------
    if (isOn (ParamIDs::mbOn))
    {

        for (int b = 0; b < MultibandCompressor::numBands; ++b)
        {
            MultibandCompressor::BandSettings s;
            s.thresholdDb = value (ParamIDs::band (b, ParamIDs::sThresh));
            s.ratio       = value (ParamIDs::band (b, ParamIDs::sRatio));
            s.attackMs    = value (ParamIDs::band (b, ParamIDs::sAttack));
            s.releaseMs   = value (ParamIDs::band (b, ParamIDs::sRelease));
            s.makeupDb    = value (ParamIDs::band (b, ParamIDs::sMakeup));
            s.kneeDb      = value (ParamIDs::band (b, ParamIDs::sKnee));
            s.fromHz      = value (ParamIDs::band (b, ParamIDs::sLo));
            s.toHz        = value (ParamIDs::band (b, ParamIDs::sHi));
            s.mode        = (MultibandCompressor::Mode) juce::jlimit (0, 2, (int) value (ParamIDs::band (b, ParamIDs::sMode)));
            multiband.setBand (b, s);
        }

        multiband.setOutput (value (ParamIDs::mbGain), isOn (ParamIDs::mbLimiter));
        multiband.setMix (value (ParamIDs::mbMix) * 0.01f);

        multiband.process (buffer);
    }
    else
    {
        multiband.clearMeters();
    }

    // ---------- Saturatie ----------
    const bool satOn = isOn (ParamIDs::satOn);
    if (satOn)
    {
        if (! satWasOn)
            saturator.reset();

        saturator.setParameters ((Saturator::Type) juce::jlimit (0, 1, juce::roundToInt (value (ParamIDs::satType))),
                                 value (ParamIDs::satDrive), value (ParamIDs::satTone),
                                 value (ParamIDs::satMix), value (ParamIDs::satOut));
        saturator.process (buffer);
    }
    satWasOn = satOn;

    // ---------- Doubler ----------
    const bool doublerOn = isOn (ParamIDs::dbOn);
    if (doublerOn)
    {
        if (! doublerWasOn)
            doubler.reset();

        doubler.setParameters (value (ParamIDs::dbAmount), value (ParamIDs::dbWidth), value (ParamIDs::dbDetune));
        doubler.process (buffer);
    }
    doublerWasOn = doublerOn;

    // ---------- Delay ----------
    const bool delayOn = isOn (ParamIDs::dlOn);
    if (delayOn)
    {
        if (! delayWasOn)
            delay.reset(); // geen oude echo's als je hem weer aanzet

        float timeMs = value (ParamIDs::dlTime);
        if (isOn (ParamIDs::dlSync))
        {
            const int division = juce::jlimit (0, delayDivisionNames.size() - 1, (int) value (ParamIDs::dlDivision));
            timeMs = (float) (60000.0 / getHostBpm() * delayDivisionBeats[division]);
        }

        delay.setParameters (timeMs, value (ParamIDs::dlFeedback), value (ParamIDs::dlHighCut),
                             isOn (ParamIDs::dlPingPong), value (ParamIDs::dlLevel), value (ParamIDs::dlDuck));
        delay.process (buffer);
    }
    delayWasOn = delayOn;

    // ---------- Reverb ----------
    const bool reverbOn = isOn (ParamIDs::rvOn);
    if (reverbOn)
    {
        if (! reverbWasOn)
            reverb.reset();

        reverb.setParameters (value (ParamIDs::rvPreDelay), value (ParamIDs::rvSize), value (ParamIDs::rvDamping),
                              value (ParamIDs::rvWidth), value (ParamIDs::rvLowCut), value (ParamIDs::rvLevel),
                              value (ParamIDs::rvDuck));
        reverb.process (buffer);
    }
    reverbWasOn = reverbOn;

    // ---------- Output gain ----------
    outputGain.setTargetValue (juce::Decibels::decibelsToGain (value (ParamIDs::outGain)));
    outputGain.applyGain (buffer, numSamples);
    storePeak (outputPeak, buffer.getMagnitude (0, numSamples));
}

void VocalRackAudioProcessor::applyFactoryPreset (int index)
{
    Presets::apply (apvts, index);
}

juce::ValueTree VocalRackAudioProcessor::stripAB (juce::ValueTree state) const
{
    if (auto child = state.getChildWithName (abTag); child.isValid())
        state.removeChild (child, nullptr);
    return state;
}

void VocalRackAudioProcessor::switchABSlot (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abSlot)
        return;

    abSlots[abSlot] = stripAB (apvts.copyState());      // huidige instellingen bewaren

    if (abSlots[slot].isValid())                         // andere slot laden (eerste keer: blijft gelijk)
    {
        // Venstergrootte en EQ-weergave horen niet bij A/B: die blijven zoals ze zijn
        auto next = abSlots[slot].createCopy();
        for (auto id : { juce::Identifier ("uiScale"), juce::Identifier ("eqView") })
            if (apvts.state.hasProperty (id))
                next.setProperty (id, apvts.state.getProperty (id), nullptr);
        apvts.replaceState (next);
    }

    abSlot = slot;
}

void VocalRackAudioProcessor::copyToOtherSlot()
{
    abSlots[1 - abSlot] = stripAB (apvts.copyState());
}

juce::AudioProcessorEditor* VocalRackAudioProcessor::createEditor()
{
    return new VocalRackAudioProcessorEditor (*this);
}

void VocalRackAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = stripAB (apvts.copyState());

    // A en B ook bewaren, zodat de vergelijking na het heropenen van je project er nog is
    juce::ValueTree ab (abTag);
    ab.setProperty ("active", abSlot, nullptr);
    for (int i = 0; i < 2; ++i)
        if (abSlots[i].isValid())
        {
            juce::ValueTree slot ("SLOT");
            slot.setProperty ("index", i, nullptr);
            slot.appendChild (stripAB (abSlots[i].createCopy()), nullptr);
            ab.appendChild (slot, nullptr);
        }
    state.appendChild (ab, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VocalRackAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    auto state = juce::ValueTree::fromXml (*xml);

    abSlots[0] = {};
    abSlots[1] = {};
    abSlot = 0;

    if (auto ab = state.getChildWithName (abTag); ab.isValid())
    {
        abSlot = juce::jlimit (0, 1, (int) ab.getProperty ("active", 0));
        for (auto slot : ab)
        {
            const int i = juce::jlimit (0, 1, (int) slot.getProperty ("index", 0));
            if (slot.getNumChildren() > 0)
                abSlots[i] = slot.getChild (0).createCopy();
        }
    }

    apvts.replaceState (stripAB (state));
}

// Dit maakt de plugin aan als de DAW hem laadt
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalRackAudioProcessor();
}

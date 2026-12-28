#include "PluginProcessor.h"
#include "PluginEditor.h"

DillaChopperProcessor::DillaChopperProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pInput   = apvts.getRawParameterValue ("input");
    pOutput  = apvts.getRawParameterValue ("output");
    pRandom  = apvts.getRawParameterValue ("randomness");
    pLoopLen = apvts.getRawParameterValue ("looplen");
    pSwing    = apvts.getRawParameterValue ("swing");
    pChoke    = apvts.getRawParameterValue ("choke");
    pFeedback = apvts.getRawParameterValue ("feedback");
    pWarmth   = apvts.getRawParameterValue ("warmth");
    pMix     = apvts.getRawParameterValue ("mix");
    for (int i = 0; i < 16; ++i)
        pPads[(size_t) i] = apvts.getRawParameterValue ("pad" + juce::String (i + 1));
}

juce::AudioProcessorValueTreeState::ParameterLayout DillaChopperProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto dbFmt  = [] (float v, int) { return juce::String (v, 1) + " dB"; };
    auto tenFmt = [] (float v, int) { return juce::String (v, 1); };
    auto pctFmt = [] (float v, int) { return juce::String ((int) std::round (v)) + " %"; };

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "input", 1 }, "Input",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (dbFmt)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "randomness", 1 }, "Randomness",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 45.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFmt)));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "looplen", 1 }, "Loop Length",
        juce::StringArray { "1 Bar", "2 Bars", "4 Bars" }, 0));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "swing", 1 }, "Dilla Swing",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.1f), 6.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (tenFmt)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "choke", 1 }, "Choke Gate",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.1f), 3.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (tenFmt)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "feedback", 1 }, "Delay Feedback",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (tenFmt)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "warmth", 1 }, "MPC Warmth",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.1f), 4.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (tenFmt)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 }, "Dry/Wet",
        juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFmt)));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (dbFmt)));

    for (int i = 0; i < 16; ++i)
    {
        p.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { "pad" + juce::String (i + 1), 1 },
            "Pad " + juce::String (i + 1),
            true));
    }

    return { p.begin(), p.end() };
}

std::array<bool, 16> DillaChopperProcessor::getActivePads() const
{
    std::array<bool, 16> active {};
    for (int i = 0; i < 16; ++i)
        active[(size_t) i] = pPads[(size_t) i] ? (pPads[(size_t) i]->load() > 0.5f) : true;
    return active;
}

std::array<int, 16> DillaChopperProcessor::getCurrentSliceMap() const
{
    return vibe::computeSliceMapping (getActivePads(), pRandom ? pRandom->load() : 0.0f);
}

void DillaChopperProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    mixer.prepare (spec);
    mixer.setMixingRule (juce::dsp::DryWetMixingRule::linear);

    inGain.reset (sampleRate, 0.02);
    outGain.reset (sampleRate, 0.02);
    inGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pInput->load()));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
}

bool DillaChopperProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void DillaChopperProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;

    inGain.setTargetValue (juce::Decibels::decibelsToGain (pInput->load()));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    mixer.setWetMixProportion (pMix->load() * 0.01f);

    float inPk = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        auto g = inGain;
        for (int i = 0; i < n; ++i)
        {
            d[i] *= g.getNextValue();
            inPk = juce::jmax (inPk, std::abs (d[i]));
        }
    }
    inGain.skip (n);
    if (inPk >= 0.99f) clipIn.store (true);

    juce::dsp::AudioBlock<float> block (buffer);
    mixer.pushDrySamples (block);

    double bpm = 87.0, ppq = 0.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto t = pos->getBpm()) bpm = *t;
            if (auto b = pos->getPpqPosition()) ppq = *b;
            playing = pos->getIsPlaying();
        }
    }
    currentBpm.store ((float) bpm);

    const int lenIdx   = juce::jlimit (0, 2, (int) std::round (pLoopLen->load()));
    const int loopBars = (lenIdx == 0) ? 1 : ((lenIdx == 1) ? 2 : 4);
    const float swing    = pSwing->load() * 0.1f;
    const float choke    = pChoke->load() * 0.1f;
    const float feedback = pFeedback->load() * 0.1f;
    const float warmth   = pWarmth->load() * 0.1f;
    const auto sliceMap = getCurrentSliceMap();

    bool fired = false;
    const int step = engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n,
                                     sliceMap, loopBars, swing, choke, warmth, feedback,
                                     bpm, ppq, playing, fired);
    currentStep.store (step);
    if (fired) chopTrig.store (true);

    mixer.mixWetSamples (block);

    float outSq = 0.0f, outPk = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        auto g = outGain;
        for (int i = 0; i < n; ++i)
        {
            d[i] *= g.getNextValue();
            outSq += d[i] * d[i];
            outPk = juce::jmax (outPk, std::abs (d[i]));
        }
    }
    outGain.skip (n);
    meterOutDb.store (juce::Decibels::gainToDecibels (std::sqrt (outSq / (float) (2 * n) + 1e-12f)));
    if (outPk >= 0.99f) clipOut.store (true);
}

juce::AudioProcessorEditor* DillaChopperProcessor::createEditor()
{
    return new DillaChopperEditor (*this);
}

void DillaChopperProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void DillaChopperProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DillaChopperProcessor();
}

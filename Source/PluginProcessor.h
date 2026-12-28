#pragma once
#include <JuceHeader.h>
#include "DillaChopperDsp.h"
#include <array>

class DillaChopperProcessor : public juce::AudioProcessor
{
public:
    DillaChopperProcessor();
    ~DillaChopperProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    std::array<bool, 16> getActivePads() const;
    std::array<int, 16>  getCurrentSliceMap() const;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> meterOutDb { -100.0f };
    std::atomic<bool>  clipIn { false }, clipOut { false };
    std::atomic<bool>  chopTrig { false };
    std::atomic<int>   currentStep { 0 };
    std::atomic<float> currentBpm { 87.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    vibe::DillaChopperEngine engine;
    juce::dsp::DryWetMixer<float> mixer { 256 };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> inGain, outGain;

    std::atomic<float> *pInput = nullptr, *pOutput = nullptr, *pRandom = nullptr,
                       *pLoopLen = nullptr, *pSwing = nullptr, *pChoke = nullptr,
                       *pFeedback = nullptr, *pWarmth = nullptr, *pMix = nullptr;
    std::array<std::atomic<float>*, 16> pPads {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DillaChopperProcessor)
};

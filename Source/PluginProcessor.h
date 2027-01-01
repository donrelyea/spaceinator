#pragma once

#include "Parameters.h"
#include "Presets.h"
#include "dsp/Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

class SpaceinatorProcessor : public juce::AudioProcessor
{
public:
    SpaceinatorProcessor();
    ~SpaceinatorProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    space::Engine engine;

    space::DisplayFrame getDisplayFrame() const { return engine.getDisplayFrame(); }
    bool isSidechainConnected() const noexcept { return sidechainConnected.load(); }
    bool isUsingExternalSidechain() const noexcept { return engine.isUsingExternalSidechain(); }
    int getCurrentProgramIndex() const noexcept { return currentProgram; }
    juce::String getCurrentPresetName() const { return currentPresetName; }
    juce::String getCurrentPresetDescription() const;
    void loadFactoryPreset (int index);

private:
    void cacheParameterPointers();
    space::EngineParams readParams() const;
    void updateLatencyFromParams();

    std::atomic<float>* amountParam = nullptr;
    std::atomic<float>* lowCutParam = nullptr;
    std::atomic<float>* highCutParam = nullptr;
    std::atomic<float>* sharpnessParam = nullptr;
    std::atomic<float>* attackParam = nullptr;
    std::atomic<float>* releaseParam = nullptr;
    std::atomic<float>* stereoModeParam = nullptr;
    std::atomic<float>* lookaheadParam = nullptr;
    std::atomic<float>* outputGainParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* deltaParam = nullptr;
    std::atomic<float>* eqOnParam = nullptr;
    std::array<std::atomic<float>*, space::kNumEqBands> eqParams {};

    std::atomic<bool> sidechainConnected { false };
    int currentProgram = 0;
    juce::String currentPresetName { "Init" };
    int lastLookahead = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpaceinatorProcessor)
};

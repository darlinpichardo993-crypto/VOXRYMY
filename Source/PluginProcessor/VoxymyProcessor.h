#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>
#include "DSP/SmoothedGain.h"
#include "Modules/ModuleChain.h"
#include "Parameters/ParameterIDs.h"
#include "Utilities/ParamRef.h"
#include "Utilities/PeakMeter.h"

namespace vox
{
class VoxymyProcessor final : public juce::AudioProcessor,
                              private juce::Timer
{
public:
    VoxymyProcessor();
    ~VoxymyProcessor() override;

    // ---- juce::AudioProcessor
    const juce::String getName() const override;
    void prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; } // reverb/delay tails arrive with Voxy Space (Stage 4)

    int getNumPrograms() override                     { return 1; }
    int getCurrentProgram() override                  { return 0; }
    void setCurrentProgram (int) override             {}
    const juce::String getProgramName (int) override  { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- VOXYMY API
    juce::AudioProcessorValueTreeState apvts;

    PeakMeter inputMeter;
    PeakMeter outputMeter;

    const ModuleChain& getModuleChain() const noexcept { return moduleChain; }
    LatencyMode getLatencyMode() const noexcept;

    /** Pushes the chain's current latency to the host. Message thread only.
        (Also runs from a 10 Hz message-thread timer; the audio thread never calls the host.) */
    void refreshLatency();

private:
    void timerCallback() override { refreshLatency(); }

    void renderBlock (juce::AudioBuffer<float>& buffer, bool bypassRequested) noexcept;
    void renderChunk (juce::AudioBuffer<float>& chunk, bool bypassRequested, const BlockContext& context) noexcept;
    BlockContext makeBlockContext() const noexcept;

    // Parameter access (looked up once, read lock-free on the audio thread)
    ParamRef bypassParam, inputGainParam, outputGainParam, latencyModeParam;

    ModuleChain moduleChain;
    SmoothedGain inputGain, outputGain;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassMix { 0.0f };
    juce::AudioBuffer<float> dryBuffer;
    std::vector<float> mixRamp;

    ProcessSetup setup;
    bool wasFullyBypassed = false;
    std::atomic<int> pendingLatency { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxymyProcessor)
};
} // namespace vox

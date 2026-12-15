#pragma once
#include "Modules/ProcessorModule.h"
#include "Utilities/ParamRef.h"
#include <juce_dsp/juce_dsp.h>
#include <vector>

namespace vox
{
class UtilityDspModule final : public ProcessorModule
{
public:
    UtilityDspModule (ModuleId id, juce::AudioProcessorValueTreeState& state);
    ModuleId id() const noexcept override { return moduleId; }
    bool isImplemented() const noexcept override { return true; }
    void prepare (const ProcessSetup& setup) override;
    void reset() noexcept override;
    void process (juce::AudioBuffer<float>& buffer, const BlockContext& context) noexcept override;

private:
    float dbToGain (float db) const noexcept;
    ModuleId moduleId;
    double sampleRate = 44100.0;
    float envelope[2] { 0.0f, 0.0f };
    float lowState[2] { 0.0f, 0.0f };
    float transientEnv[2] { 0.0f, 0.0f };
    std::vector<float> delayL, delayR;
    size_t delayWrite = 0;
    float lfoPhase = 0.0f;
    juce::dsp::Reverb reverb;

    ParamRef dynEnable, compEnable, compThreshold, compRatio, compAttack, compRelease, compKnee, compMakeup, compMix;
    ParamRef gateEnable, gateThreshold, gateRange, gateAttack, gateRelease, transEnable, transAttack, transSustain;
    ParamRef deessEnable, deessFreq, deessThreshold, deessAmount, deessMode, deessListen;
    ParamRef spaceEnable, reverbEnable, reverbType, reverbDecay, reverbPredelay, reverbTone, reverbMix;
    ParamRef delayEnable, delaySync, delayTime, delayDivision, delayFeedback, delayFilter, delayPingPong, delayMix;
    ParamRef duckAmount, duckRelease;
    ParamRef fxEnable, chorusEnable, chorusRate, chorusDepth, chorusMix, doublerEnable, doublerWidth;
    ParamRef doublerDetune, doublerMix, telephoneEnable, telephoneAmount, radioEnable, radioAmount;
};
} // namespace vox

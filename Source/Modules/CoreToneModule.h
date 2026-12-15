#pragma once
#include "Modules/ProcessorModule.h"
#include "Utilities/ParamRef.h"
#include <array>

namespace vox
{
/** First real-time tone-processing modules. All coefficient calculations are scalar
    and allocation-free; the audio callback never creates JUCE coefficient objects. */
class CoreToneModule final : public ProcessorModule
{
public:
    CoreToneModule (ModuleId moduleId, juce::AudioProcessorValueTreeState& state);
    ModuleId id() const noexcept override { return moduleId; }
    bool isImplemented() const noexcept override { return true; }
    void prepare (const ProcessSetup& setup) override;
    void reset() noexcept override;
    void process (juce::AudioBuffer<float>& buffer, const BlockContext& context) noexcept override;

private:
    struct Biquad
    {
        float b0=1.0f, b1=0.0f, b2=0.0f, a1=0.0f, a2=0.0f, z1=0.0f, z2=0.0f;
        void identity() noexcept { b0=1.0f; b1=b2=a1=a2=z1=z2=0.0f; }
        void highPass (double sr, float hz, float q) noexcept;
        void lowPass (double sr, float hz, float q) noexcept;
        void peak (double sr, float hz, float q, float gainDb) noexcept;
        void highShelf (double sr, float hz, float gainDb) noexcept;
        float tick (float x) noexcept;
    };
    void updateFilters() noexcept;
    ModuleId moduleId;
    double sampleRate = 44100.0;
    int channels = 2;
    std::array<Biquad,2> hp, lp, bands[4], airShelf;
    ParamRef preampEnable, preampDrive, preampCharacter, preampOutput;
    ParamRef eqEnable, eqLowCutEnable, eqLowCutFreq, eqHighCutEnable, eqHighCutFreq;
    ParamRef eqB1Freq, eqB1Gain, eqB1Q, eqB2Freq, eqB2Gain, eqB2Q;
    ParamRef eqB3Freq, eqB3Gain, eqB3Q, eqB4Freq, eqB4Gain, eqB4Q;
    ParamRef satEnable, satType, satDrive, satTone, satMix, satOutput;
    ParamRef airEnable, airAmount, airFrequency, airPresence, airBrightness;
};
} // namespace vox

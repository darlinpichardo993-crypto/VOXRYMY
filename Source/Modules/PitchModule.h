#pragma once
#include "Modules/ProcessorModule.h"
#include "Utilities/ParamRef.h"
#include <array>
#include <vector>

namespace vox
{
class PitchModule final : public ProcessorModule
{
public:
    PitchModule (ModuleId, juce::AudioProcessorValueTreeState&);
    ModuleId id() const noexcept override { return moduleId; }
    bool isImplemented() const noexcept override { return true; }
    void prepare (const ProcessSetup&) override;
    void reset() noexcept override;
    void process (juce::AudioBuffer<float>&, const BlockContext&) noexcept override;

private:
    struct Shifter
    {
        std::vector<float> ring;
        size_t write = 0;
        float phase = 0.0f;
        float process (float input, float ratio, float sampleRate, float windowMs) noexcept;
        void reset() noexcept;
    };
    float detectPitch() noexcept;
    float quantiseMidi (float midi) const noexcept;
    float quantiseMidiForKeyScale (float midi, int key, int scale) const noexcept;
    float harmonySemitones (int interval, float midi) const noexcept;
    ModuleId moduleId;
    double sampleRate = 44100.0;
    std::vector<float> analysis;
    size_t analysisWrite = 0;
    int analysisCount = 0;
    float detectedMidi = 60.0f;
    float smoothedMidi = 60.0f;
    float vibratoPhase = 0.0f;
    std::array<Shifter, 2> tuneShift;
    Shifter voice1, voice2;
    ParamRef tuneEnable,tuneKey,tuneScale,tuneRetuneSpeed,tuneAmount,tuneHumanize,tuneVibratoDepth,tuneVibratoRate,tuneVocalRange;
    ParamRef harmEnable,harmMode,harmKey,harmScale,harmV1Enable,harmV1Interval,harmV1Level,harmV1Pan,harmV1Formant;
    ParamRef harmV2Enable,harmV2Interval,harmV2Level,harmV2Pan,harmV2Formant;
};
} // namespace vox

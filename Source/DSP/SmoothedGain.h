#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace vox
{
/** Click-free gain stage with a linear per-sample ramp.
    prepare() allocates; every other member is real-time safe. */
class SmoothedGain
{
public:
    void prepare (double sampleRate, int maxBlockSize, double rampSeconds = 0.03);

    /** Jump straight to a gain (no ramp). */
    void snapToDb (float db) noexcept;

    /** Ramp to a new gain. Calling this every block with an unchanged value is free. */
    void setTargetDb (float db) noexcept;

    /** Applies the gain to samples [0, numSamples) of every channel in the buffer. */
    void process (juce::AudioBuffer<float>& buffer, int numSamples) noexcept;

    bool  isSmoothing() const noexcept     { return gain.isSmoothing(); }
    float getTargetGain() const noexcept   { return gain.getTargetValue(); }

private:
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gain { 1.0f };
    std::vector<float> ramp;
};
} // namespace vox

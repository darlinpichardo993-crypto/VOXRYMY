#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <cmath>

namespace vox
{
/** Lock-free, allocation-free read access to one parameter's denormalised value.
    Create it on the message thread (constructor looks the parameter up),
    read it from the audio thread. */
class ParamRef
{
public:
    ParamRef() = default;

    ParamRef (juce::AudioProcessorValueTreeState& state, const char* parameterId)
        : raw (state.getRawParameterValue (parameterId))
    {
        jassert (raw != nullptr); // unknown parameter ID
    }

    float get() const noexcept     { return raw != nullptr ? raw->load (std::memory_order_relaxed) : 0.0f; }
    bool  getBool() const noexcept { return get() >= 0.5f; }
    int   getIndex() const noexcept { return (int) std::lround (get()); }
    bool  isValid() const noexcept { return raw != nullptr; }

private:
    std::atomic<float>* raw = nullptr;
};
} // namespace vox

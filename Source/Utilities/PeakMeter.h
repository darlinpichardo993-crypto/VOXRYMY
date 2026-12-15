#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>

namespace vox
{
/** Audio-thread -> GUI peak transfer. The audio thread raises the stored peak
    (wait-free for the single writer); the GUI reads and clears it. */
class PeakMeter
{
public:
    static constexpr int kMaxChannels = 2;

    void update (const juce::AudioBuffer<float>& buffer, int startSample, int numSamples) noexcept
    {
        const int n = juce::jmin (buffer.getNumChannels(), kMaxChannels);

        for (int ch = 0; ch < n; ++ch)
        {
            const float mag = buffer.getMagnitude (ch, startSample, numSamples);
            auto& slot = peaks[(size_t) ch];
            float current = slot.load (std::memory_order_relaxed);

            while (mag > current
                   && ! slot.compare_exchange_weak (current, mag, std::memory_order_relaxed))
            {}
        }
    }

    /** Returns the peak since the last call and resets it (GUI thread). */
    float exchangePeak (int channel) noexcept
    {
        return peaks[(size_t) juce::jlimit (0, kMaxChannels - 1, channel)].exchange (0.0f, std::memory_order_relaxed);
    }

private:
    std::array<std::atomic<float>, kMaxChannels> peaks {};
};
} // namespace vox

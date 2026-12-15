#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <vector>

namespace vox::test
{
using Channels = std::vector<std::vector<float>>;

/** Puts a processor into a mono or stereo layout and calls prepareToPlay. */
inline void prepare (juce::AudioProcessor& p, double sampleRate, int maxBlock, int numChannels = 2)
{
    juce::AudioProcessor::BusesLayout layout;
    const auto set = numChannels == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
    layout.inputBuses.add (set);
    layout.outputBuses.add (set);

    const bool ok = p.setBusesLayout (layout);
    jassert (ok);
    juce::ignoreUnused (ok);

    p.setRateAndBufferSizeDetails (sampleRate, maxBlock);
    p.prepareToPlay (sampleRate, maxBlock);
}

/** Streams `input` through the processor, cycling through `blockSizes`.
    `beforeBlock(blockIndex)` runs before each block (e.g. to change parameters). */
inline Channels run (juce::AudioProcessor& p, const Channels& input, const std::vector<int>& blockSizes,
                     const std::function<void (int)>& beforeBlock = {}, bool useBypassedCall = false)
{
    const int numChannels = (int) input.size();
    const int total = (int) input[0].size();
    int maxBlock = 1;

    for (int b : blockSizes)
        maxBlock = std::max (maxBlock, b);

    juce::AudioBuffer<float> storage (numChannels, maxBlock);
    juce::MidiBuffer midi;
    Channels out ((size_t) numChannels, std::vector<float> ((size_t) total));

    int pos = 0, blockIndex = 0;

    while (pos < total)
    {
        const int n = std::min (blockSizes[(size_t) blockIndex % blockSizes.size()], total - pos);

        if (beforeBlock)
            beforeBlock (blockIndex);

        for (int ch = 0; ch < numChannels; ++ch)
            std::copy_n (input[(size_t) ch].begin() + pos, n, storage.getWritePointer (ch));

        juce::AudioBuffer<float> block (storage.getArrayOfWritePointers(), numChannels, 0, n);

        if (useBypassedCall)
            p.processBlockBypassed (block, midi);
        else
            p.processBlock (block, midi);

        for (int ch = 0; ch < numChannels; ++ch)
            std::copy_n (block.getReadPointer (ch), n, out[(size_t) ch].begin() + pos);

        pos += n;
        ++blockIndex;
    }

    return out;
}

inline void setParam (juce::AudioProcessorValueTreeState& apvts, const char* id, float denormalisedValue)
{
    auto* p = apvts.getParameter (id);
    jassert (p != nullptr);
    p->setValueNotifyingHost (p->convertTo0to1 (denormalisedValue));
}

inline float getParam (juce::AudioProcessorValueTreeState& apvts, const char* id)
{
    return apvts.getRawParameterValue (id)->load();
}
} // namespace vox::test

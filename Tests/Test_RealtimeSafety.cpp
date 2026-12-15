#include <catch2/catch_test_macros.hpp>
#include <atomic>
#include "Harness/AllocationGuard.h"
#include "Harness/ProcessorRunner.h"
#include "Harness/TestSignals.h"
#include "Parameters/ParameterIDs.h"
#include "PluginProcessor/VoxymyProcessor.h"

using namespace vox;
using namespace vox::test;

namespace { std::atomic<void*> escapeSink { nullptr }; } // makes the optimiser keep the allocation

TEST_CASE ("The test allocation counter itself works", "[realtime][harness]")
{
    AllocationScope scope;
    auto* p = new int[64];
    escapeSink.store (p);
    CHECK (scope.allocations() >= 1);
    delete[] p;
}

TEST_CASE ("processBlock performs no heap allocation (including automation and bypass changes)", "[realtime]")
{
    const double sr = 48000.0;
    VoxymyProcessor p;
    prepare (p, sr, 512);

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    juce::Random random (99);
    const auto noise = whiteNoise (512, 4u, 0.3f);

    auto fill = [&]
    {
        for (int ch = 0; ch < 2; ++ch)
            std::copy (noise.begin(), noise.end(), buffer.getWritePointer (ch));
    };

    // Warm-up outside the measured scope (first-use initialisation in the host libraries).
    for (int i = 0; i < 4; ++i)
    {
        fill();
        p.processBlock (buffer, midi);
    }

    AllocationScope scope;

    for (int block = 0; block < 600; ++block)
    {
        // "Host automation" arriving on the audio thread.
        if (block % 7 == 0) p.apvts.getParameter (pid::globalInputGain)->setValueNotifyingHost (random.nextFloat());
        if (block % 11 == 0) p.apvts.getParameter (pid::globalOutputGain)->setValueNotifyingHost (random.nextFloat());
        if (block % 150 == 20) p.apvts.getParameter (pid::globalBypass)->setValueNotifyingHost (1.0f);
        if (block % 150 == 90) p.apvts.getParameter (pid::globalBypass)->setValueNotifyingHost (0.0f);

        fill();
        p.processBlock (buffer, midi);
        p.processBlockBypassed (buffer, midi);
    }

    CHECK (scope.allocations() == 0);
}

TEST_CASE ("processBlock with oversized and tiny blocks allocates nothing", "[realtime]")
{
    VoxymyProcessor p;
    prepare (p, 44100.0, 256);

    juce::AudioBuffer<float> big (2, 1000), tiny (2, 1);
    big.clear();
    tiny.clear();
    juce::MidiBuffer midi;
    p.processBlock (big, midi);
    p.processBlock (tiny, midi);

    AllocationScope scope;

    for (int i = 0; i < 50; ++i)
    {
        p.processBlock (big, midi);
        p.processBlock (tiny, midi);
    }

    CHECK (scope.allocations() == 0);
}

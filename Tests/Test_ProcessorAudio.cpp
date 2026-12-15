#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "Harness/Measurements.h"
#include "Harness/ProcessorRunner.h"
#include "Harness/TestSignals.h"
#include "Parameters/ParameterIDs.h"
#include "PluginProcessor/VoxymyProcessor.h"

using namespace vox;
using namespace vox::test;

namespace
{
Channels stereoTestSignal (double sr, int n)
{
    return { add (sine (440.0, sr, n, 0.4f), whiteNoise (n, 11u, 0.1f)),
             add (sine (997.0, sr, n, 0.3f, 0.7), whiteNoise (n, 23u, 0.1f)) };
}
}

TEST_CASE ("Unity settings are a bit-exact pass-through at every sample rate and buffer size", "[audio]")
{
    const double sampleRate = GENERATE (44100.0, 48000.0, 88200.0, 96000.0);
    const std::vector<int> blocks = GENERATE (std::vector<int> { 1 },
                                              std::vector<int> { 64 },
                                              std::vector<int> { 480 },
                                              std::vector<int> { 512 },
                                              std::vector<int> { 4096 },
                                              std::vector<int> { 7, 13, 29, 1024, 3 });
    INFO ("sampleRate " << sampleRate << " first block " << blocks[0]);

    VoxymyProcessor p;
    prepare (p, sampleRate, 4096, 2);

    const auto in = stereoTestSignal (sampleRate, 12000);
    const auto out = run (p, in, blocks);

    for (size_t ch = 0; ch < 2; ++ch)
        CHECK (bitExact (in[ch], out[ch]));
}

TEST_CASE ("Mono layout is processed and stays mono", "[audio]")
{
    VoxymyProcessor p;
    prepare (p, 48000.0, 512, 1);
    CHECK (p.getTotalNumInputChannels() == 1);
    CHECK (p.getTotalNumOutputChannels() == 1);

    const Channels in { add (sine (330.0, 48000.0, 9000, 0.4f), whiteNoise (9000, 5u, 0.1f)) };
    const auto out = run (p, in, { 128, 500 });
    CHECK (bitExact (in[0], out[0]));

    setParam (p.apvts, pid::globalInputGain, 6.0f);
    const auto loud = run (p, in, { 256 });
    CHECK (rmsDb (loud[0], 6000) - rmsDb (in[0], 6000) == Catch::Approx (6.02).margin (0.05));
}

TEST_CASE ("Only mono and stereo layouts with matching in/out are accepted", "[audio]")
{
    VoxymyProcessor p;
    using Set = juce::AudioChannelSet;

    auto layout = [] (const Set& in, const Set& out)
    {
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (in);
        l.outputBuses.add (out);
        return l;
    };

    CHECK (p.isBusesLayoutSupported (layout (Set::mono(), Set::mono())));
    CHECK (p.isBusesLayoutSupported (layout (Set::stereo(), Set::stereo())));
    CHECK_FALSE (p.isBusesLayoutSupported (layout (Set::mono(), Set::stereo())));
    CHECK_FALSE (p.isBusesLayoutSupported (layout (Set::stereo(), Set::mono())));
    CHECK_FALSE (p.isBusesLayoutSupported (layout (Set::create5point1(), Set::create5point1())));
    CHECK_FALSE (p.isBusesLayoutSupported (layout (Set::disabled(), Set::disabled())));
}

TEST_CASE ("Input and output gain apply the requested dB", "[audio]")
{
    const double sr = 48000.0;
    VoxymyProcessor p;
    prepare (p, sr, 512);

    const Channels in { sine (1000.0, sr, 24000, 0.25f), sine (1000.0, sr, 24000, 0.25f) };
    const double inDb = rmsDb (in[0], 12000);

    setParam (p.apvts, pid::globalInputGain, 6.0f);
    setParam (p.apvts, pid::globalOutputGain, -12.0f);
    p.prepareToPlay (sr, 512); // snap smoothers to the new targets

    const auto out = run (p, in, { 512 });
    CHECK (rmsDb (out[0], 12000) - inDb == Catch::Approx (-5.98).margin (0.05));
    CHECK (rmsDb (out[1], 12000) - inDb == Catch::Approx (-5.98).margin (0.05));
}

TEST_CASE ("Gain changes are ramped: no clicks, monotonic, reach the target", "[audio]")
{
    const double sr = 48000.0;
    VoxymyProcessor p;
    prepare (p, sr, 512);

    const Channels in { dc (0.5f, 48000), dc (0.5f, 48000) };
    const auto out = run (p, in, { 480 }, [&] (int block)
    {
        if (block == 20)
            setParam (p.apvts, pid::globalOutputGain, -24.0f);
    });

    const double target = 0.5 * std::pow (10.0, -24.0 / 20.0);
    const double rampSamples = 0.03 * sr;
    const double expectedStep = (0.5 - target) / rampSamples;

    CHECK (maxAbsStep (out[0]) <= expectedStep * 1.25);
    CHECK (out[0].back() == Catch::Approx (target).margin (1.0e-4));

    for (size_t i = 1; i < out[0].size(); ++i)
        REQUIRE (out[0][i] <= out[0][i - 1] + 1.0e-7f);
}

TEST_CASE ("Bypass is exact, click-free and works through both host call paths", "[audio]")
{
    const double sr = 48000.0;
    const auto in = stereoTestSignal (sr, 48000);

    SECTION ("bypass parameter via processBlock")
    {
        VoxymyProcessor p;
        prepare (p, sr, 512);
        setParam (p.apvts, pid::globalInputGain, 12.0f);

        const auto out = run (p, in, { 256 }, [&] (int block)
        {
            if (block == 40)
                setParam (p.apvts, pid::globalBypass, 1.0f);
        });

        const size_t settled = (size_t) (40 * 256 + 2000);
        CHECK (bitExact (in[0], out[0], settled));
        CHECK (bitExact (in[1], out[1], settled));
    }

    SECTION ("host bypass via processBlockBypassed")
    {
        VoxymyProcessor p;
        prepare (p, sr, 512);
        setParam (p.apvts, pid::globalOutputGain, -9.0f);
        const auto out = run (p, in, { 300 }, {}, true);
        CHECK (bitExact (in[0], out[0], 2000));
    }

    SECTION ("engaging and releasing bypass never steps")
    {
        VoxymyProcessor p;
        prepare (p, sr, 512);
        setParam (p.apvts, pid::globalOutputGain, -24.0f);

        const Channels constant { dc (0.5f, 48000), dc (0.5f, 48000) };
        const auto out = run (p, constant, { 128 }, [&] (int block)
        {
            if (block == 150) setParam (p.apvts, pid::globalBypass, 1.0f);
            if (block == 300) setParam (p.apvts, pid::globalBypass, 0.0f);
        });

        // Signal moves between 0.5 and 0.5*10^(-24/20); the 15 ms crossfade bounds the step.
        const double expectedStep = (0.5 - 0.5 * std::pow (10.0, -24.0 / 20.0)) / (0.015 * sr);
        CHECK (maxAbsStep (out[0], 2000) <= expectedStep * 1.3);
    }
}

TEST_CASE ("Silence in gives exact silence out (no denormals, no DC)", "[audio]")
{
    VoxymyProcessor p;
    prepare (p, 44100.0, 512);
    setParam (p.apvts, pid::globalInputGain, 24.0f);

    const Channels silence { dc (0.0f, 88200), dc (0.0f, 88200) };
    const auto out = run (p, silence, { 512 });
    CHECK (peak (out[0]) == 0.0);
    CHECK (peak (out[1]) == 0.0);
}

TEST_CASE ("Hosts may deliver more samples than announced in prepareToPlay", "[audio]")
{
    const double sr = 48000.0;
    VoxymyProcessor p;
    prepare (p, sr, 128);               // announced maximum 128 ...
    setParam (p.apvts, pid::globalInputGain, 6.0f);
    p.prepareToPlay (sr, 128);

    const auto in = stereoTestSignal (sr, 20000);
    const auto out = run (p, in, { 5000 }); // ... but blocks of 5000 arrive

    CHECK (allFinite (out[0]));
    CHECK (rmsDb (out[0], 10000) - rmsDb (in[0], 10000) == Catch::Approx (6.02).margin (0.05));
}

TEST_CASE ("Re-preparing at a different sample rate and block size keeps working", "[audio]")
{
    VoxymyProcessor p;

    for (double sr : { 44100.0, 96000.0, 48000.0, 88200.0 })
    {
        for (int block : { 32, 2048, 100 })
        {
            prepare (p, sr, block);
            const auto in = stereoTestSignal (sr, 6000);
            const auto out = run (p, in, { block });
            REQUIRE (bitExact (in[0], out[0]));
        }
    }
}

TEST_CASE ("Automating every parameter randomly never produces invalid audio", "[audio][automation]")
{
    const double sr = 48000.0;
    VoxymyProcessor p;
    prepare (p, sr, 256);

    juce::Random random (1234);
    const auto in = stereoTestSignal (sr, 100000);

    const auto out = run (p, in, { 256, 100, 37 }, [&] (int)
    {
        for (auto* param : p.getParameters())
            if (random.nextInt (8) == 0)
                param->setValueNotifyingHost (random.nextFloat());
    });

    CHECK (allFinite (out[0]));
    CHECK (allFinite (out[1]));
    // Other enabled modules can add gain too (EQ bands, Air, compressor makeup,
    // preamp/saturation output and transient shaping). The global-gain-only
    // estimate is therefore not a valid ceiling for this all-parameters stress test.
    // Keep a generous absolute runaway guard while the finite checks above catch NaN/Inf.
    CHECK (peak (out[0]) < 1.0e6);
}

TEST_CASE ("Latency: zero in every mode while no module adds any", "[latency]")
{
    VoxymyProcessor p;
    prepare (p, 48000.0, 512);

    for (float mode : { 0.0f, 1.0f, 2.0f })
    {
        setParam (p.apvts, pid::globalLatencyMode, mode);
        p.prepareToPlay (48000.0, 512);
        run (p, stereoTestSignal (48000.0, 2048), { 512 });
        p.refreshLatency();
        INFO ("mode " << mode);
        CHECK (p.getLatencySamples() == 0);
        CHECK (p.getModuleChain().getTotalLatencySamples() == 0);
    }

    setParam (p.apvts, pid::globalLatencyMode, 0.0f);
    CHECK (p.getLatencyMode() == LatencyMode::Zero);
    setParam (p.apvts, pid::globalLatencyMode, 2.0f);
    CHECK (p.getLatencyMode() == LatencyMode::HighQuality);
}

TEST_CASE ("Level meters report the processed signal", "[audio][meters]")
{
    VoxymyProcessor p;
    prepare (p, 48000.0, 512);
    setParam (p.apvts, pid::globalOutputGain, -6.0f);
    p.prepareToPlay (48000.0, 512);

    const Channels in { dc (0.5f, 4096), dc (0.25f, 4096) };
    run (p, in, { 512 });

    CHECK (p.inputMeter.exchangePeak (0) == Catch::Approx (0.5f));
    CHECK (p.inputMeter.exchangePeak (1) == Catch::Approx (0.25f));
    CHECK (p.outputMeter.exchangePeak (0) == Catch::Approx (0.5f * 0.5011872f).margin (1.0e-4));
    CHECK (p.inputMeter.exchangePeak (0) == 0.0f); // cleared by the previous read
}

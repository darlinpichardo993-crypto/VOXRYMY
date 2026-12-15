// Self-tests of the measurement harness: a validation tool that is itself unverified is worthless.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include "Harness/Measurements.h"
#include "Harness/TestSignals.h"

using namespace vox::test;

TEST_CASE ("Harness: sine RMS and peak are correct", "[harness]")
{
    const auto s = sine (1000.0, 48000.0, 48000, 0.5f);
    CHECK (rms (s) == Catch::Approx (0.5 / std::sqrt (2.0)).epsilon (1.0e-4));
    CHECK (peak (s) == Catch::Approx (0.5).epsilon (1.0e-3));
    CHECK (rmsDb (s) == Catch::Approx (-9.03).margin (0.01));
}

TEST_CASE ("Harness: detectors see what they should", "[harness]")
{
    auto s = dc (0.1f, 100);
    CHECK (maxAbsStep (s) == 0.0);
    s[50] = 0.9f;
    CHECK (maxAbsStep (s) == Catch::Approx (0.8).margin (1.0e-6));

    CHECK (bitExact (dc (0.3f, 10), dc (0.3f, 10)));
    CHECK_FALSE (bitExact (dc (0.3f, 10), dc (0.30000001f + 1.0e-6f, 10)));
    CHECK (maxAbsDiff (dc (0.3f, 10), dc (0.2f, 10)) == Catch::Approx (0.1).margin (1.0e-6));

    auto bad = dc (0.0f, 4);
    CHECK (allFinite (bad));
    bad[2] = std::numeric_limits<float>::quiet_NaN();
    CHECK_FALSE (allFinite (bad));
}

TEST_CASE ("Harness: generators are deterministic and bounded", "[harness]")
{
    CHECK (whiteNoise (1000, 7u) == whiteNoise (1000, 7u));
    CHECK (whiteNoise (1000, 7u) != whiteNoise (1000, 8u));
    CHECK (peak (whiteNoise (50000, 3u, 0.5f)) <= 0.5);
    CHECK (rms (whiteNoise (50000, 3u, 0.5f)) == Catch::Approx (0.5 / std::sqrt (3.0)).epsilon (0.02));

    const auto imp = impulse (16, 5, 0.75f);
    CHECK (imp[5] == 0.75f);
    CHECK (imp[4] == 0.0f);

    const auto sweep = logSweep (20.0, 20000.0, 48000.0, 48000, 0.5f);
    CHECK (peak (sweep) <= 0.5001);
    CHECK (allFinite (sweep));
}

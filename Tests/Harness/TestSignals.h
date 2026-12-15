#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

namespace vox::test
{
inline std::vector<float> sine (double freq, double sampleRate, int n, float amp = 0.5f, double phase = 0.0)
{
    std::vector<float> v ((size_t) n);

    for (int i = 0; i < n; ++i)
        v[(size_t) i] = amp * (float) std::sin (phase + 6.283185307179586 * freq * (double) i / sampleRate);

    return v;
}

inline std::vector<float> dc (float value, int n) { return std::vector<float> ((size_t) n, value); }

/** Deterministic white noise in [-amp, amp] (xorshift32). */
inline std::vector<float> whiteNoise (int n, std::uint32_t seed = 1u, float amp = 0.5f)
{
    std::vector<float> v ((size_t) n);
    std::uint32_t x = seed != 0 ? seed : 1u;

    for (auto& s : v)
    {
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        s = amp * ((float) (x & 0xFFFFFF) / (float) 0x7FFFFF - 1.0f);
    }

    return v;
}

inline std::vector<float> impulse (int n, int position = 0, float amp = 1.0f)
{
    std::vector<float> v ((size_t) n, 0.0f);

    if (position >= 0 && position < n)
        v[(size_t) position] = amp;

    return v;
}

/** Logarithmic sine sweep f0 -> f1. */
inline std::vector<float> logSweep (double f0, double f1, double sampleRate, int n, float amp = 0.5f)
{
    std::vector<float> v ((size_t) n);
    const double duration = (double) n / sampleRate;
    const double k = std::log (f1 / f0);

    for (int i = 0; i < n; ++i)
    {
        const double t = (double) i / sampleRate;
        const double phase = 6.283185307179586 * f0 * duration / k * (std::exp (t * k / duration) - 1.0);
        v[(size_t) i] = amp * (float) std::sin (phase);
    }

    return v;
}

inline std::vector<float> add (const std::vector<float>& a, const std::vector<float>& b)
{
    std::vector<float> r (a.size());

    for (size_t i = 0; i < a.size(); ++i)
        r[i] = a[i] + b[i];

    return r;
}
} // namespace vox::test

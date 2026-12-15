#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace vox::test
{
inline double rms (const std::vector<float>& v, size_t from = 0, size_t to = (size_t) -1)
{
    to = std::min (to, v.size());
    double acc = 0.0;

    for (size_t i = from; i < to; ++i)
        acc += (double) v[i] * (double) v[i];

    return to > from ? std::sqrt (acc / (double) (to - from)) : 0.0;
}

inline double toDb (double linear) { return 20.0 * std::log10 (std::max (linear, 1.0e-12)); }

inline double rmsDb (const std::vector<float>& v, size_t from = 0, size_t to = (size_t) -1) { return toDb (rms (v, from, to)); }

inline double peak (const std::vector<float>& v)
{
    double p = 0.0;

    for (float s : v)
        p = std::max (p, (double) std::abs (s));

    return p;
}

/** Largest sample-to-sample difference: a click detector. */
inline double maxAbsStep (const std::vector<float>& v, size_t from = 1, size_t to = (size_t) -1)
{
    to = std::min (to, v.size());
    double m = 0.0;

    for (size_t i = std::max<size_t> (from, 1); i < to; ++i)
        m = std::max (m, (double) std::abs (v[i] - v[i - 1]));

    return m;
}

inline double maxAbsDiff (const std::vector<float>& a, const std::vector<float>& b, size_t from = 0)
{
    double m = 0.0;

    for (size_t i = from; i < std::min (a.size(), b.size()); ++i)
        m = std::max (m, (double) std::abs (a[i] - b[i]));

    return m;
}

inline bool bitExact (const std::vector<float>& a, const std::vector<float>& b, size_t from = 0)
{
    if (a.size() != b.size())
        return false;

    for (size_t i = from; i < a.size(); ++i)
        if (a[i] != b[i])
            return false;

    return true;
}

inline bool allFinite (const std::vector<float>& v)
{
    return std::all_of (v.begin(), v.end(), [] (float s) { return std::isfinite (s); });
}
} // namespace vox::test

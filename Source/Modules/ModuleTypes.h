#pragma once
#include <array>
#include "Parameters/ParameterChoices.h"

namespace vox
{
/** The eleven planned processing modules. Do not reorder (used as array indices). */
enum class ModuleId : int
{
    Tune = 0, Harmony, Preamp, Eq, Dynamics, DeEsser, Saturation, Air, Space, Fx, Analyzer
};

inline constexpr int kNumModules = 11;

/** Signal-flow order of the chain. */
inline constexpr std::array<ModuleId, kNumModules> kProcessingOrder {
    ModuleId::Tune, ModuleId::Harmony, ModuleId::Preamp, ModuleId::Eq, ModuleId::Dynamics,
    ModuleId::DeEsser, ModuleId::Saturation, ModuleId::Air, ModuleId::Space, ModuleId::Fx,
    ModuleId::Analyzer
};

constexpr const char* moduleName (ModuleId id) noexcept
{
    switch (id)
    {
        case ModuleId::Tune:       return "VOXY TUNE";
        case ModuleId::Harmony:    return "VOXY HARMONY";
        case ModuleId::Preamp:     return "VOXY PREAMP";
        case ModuleId::Eq:         return "VOXY EQ";
        case ModuleId::Dynamics:   return "VOXY DYNAMICS";
        case ModuleId::DeEsser:    return "VOXY DE-ESSER";
        case ModuleId::Saturation: return "VOXY SATURATION";
        case ModuleId::Air:        return "VOXY AIR";
        case ModuleId::Space:      return "VOXY SPACE";
        case ModuleId::Fx:         return "VOXY FX";
        case ModuleId::Analyzer:   return "VOXY ANALYZER";
    }
    return "?";
}

/** Development stage in which the module's DSP is scheduled (see DEVELOPMENT_STATUS.md). */
constexpr int plannedStage (ModuleId id) noexcept
{
    switch (id)
    {
        case ModuleId::Preamp: case ModuleId::Eq: case ModuleId::Saturation: case ModuleId::Air: return 2;
        case ModuleId::Dynamics: case ModuleId::DeEsser:                                          return 3;
        case ModuleId::Space: case ModuleId::Fx:                                                  return 4;
        case ModuleId::Tune:                                                                      return 5;
        case ModuleId::Harmony:                                                                   return 6;
        case ModuleId::Analyzer:                                                                  return 7;
    }
    return 0;
}

/** Everything a module needs to allocate and configure itself. */
struct ProcessSetup
{
    double sampleRate = 44100.0;
    int maxBlockSize = 512;
    int numChannels = 2;                       // 1 (mono) or 2 (stereo)
    LatencyMode latencyMode = LatencyMode::Low;
};

/** Per-block information, filled on the audio thread without allocation. */
struct BlockContext
{
    LatencyMode latencyMode = LatencyMode::Low;
    double bpm = 120.0;
    bool hasBpm = false;
    bool isPlaying = false;
};
} // namespace vox

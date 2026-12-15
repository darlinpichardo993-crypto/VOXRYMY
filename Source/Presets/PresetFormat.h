#pragma once
#include <array>

// Stage 0 only defines the data-model constants of the preset system.
// There is NO preset manager yet (planned: Stage 8).

namespace vox::presets
{
inline constexpr const char* kFileExtension = ".voxpreset";

inline constexpr std::array<const char*, 10> kCategories {
    "Bachata", "R&B", "Reggaeton", "Trap", "Pop", "Rap",
    "Female Vocals", "Dubs", "Backing Vocals", "FX"
};
} // namespace vox::presets

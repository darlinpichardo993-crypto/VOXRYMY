#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace vox::state
{
inline constexpr const char* kPropStateVersion = "stateVersion";
inline constexpr const char* kPropUiWidth      = "uiWidth";
inline constexpr const char* kPropUiHeight     = "uiHeight";

enum class RestoreResult
{
    Ok,              // restored
    OkNewerVersion,  // restored best-effort from a state written by a newer plugin version
    InvalidData      // not a VOXYMY state; nothing was changed
};

/** Snapshot of all parameters plus format version and UI size. Message thread only. */
juce::ValueTree createStateTree (juce::AudioProcessorValueTreeState& apvts);

void toBinary (juce::AudioProcessorValueTreeState& apvts, juce::MemoryBlock& destination);

/** Restores a snapshot. Guarantees, whatever the input contains:
    - every parameter ends up with a legal value (missing / non-numeric / non-finite -> default,
      out-of-range -> clamped),
    - unknown parameter IDs are ignored,
    - invalid data leaves the current state untouched. Message thread only. */
RestoreResult restoreFromTree (juce::AudioProcessorValueTreeState& apvts, const juce::ValueTree& tree);
RestoreResult restoreFromBinary (juce::AudioProcessorValueTreeState& apvts, const void* data, int sizeInBytes);

/** Upgrades an older state tree in place to kStateVersion. Hook for future format changes. */
void migrate (juce::ValueTree& tree, int fromVersion);
} // namespace vox::state

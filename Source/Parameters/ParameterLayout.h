#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace vox
{
/** Builds the complete, grouped parameter set of the plugin.
    Defined in ParameterLayout.cpp; IDs live in ParameterIDs.h. */
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
} // namespace vox

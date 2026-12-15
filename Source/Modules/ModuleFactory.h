#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>
#include "Modules/ProcessorModule.h"

namespace vox
{
/** Creates one module. A module's constructor looks up its own parameters in `apvts`
    (via ParamRef), so it never touches the APVTS from the audio thread. */
std::unique_ptr<ProcessorModule> createModule (ModuleId id, juce::AudioProcessorValueTreeState& apvts);

/** Creates the full chain in kProcessingOrder.
    Each later stage swaps the UnimplementedModule for the real module in createModule(). */
std::vector<std::unique_ptr<ProcessorModule>> createDefaultModules (juce::AudioProcessorValueTreeState& apvts);
} // namespace vox

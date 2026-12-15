#include "Modules/ModuleFactory.h"

namespace vox
{
std::unique_ptr<ProcessorModule> createModule (ModuleId id, juce::AudioProcessorValueTreeState& apvts)
{
    juce::ignoreUnused (apvts);

    // Stage 0: no DSP module exists yet. When a module is implemented and has passed
    // its tests, add `if (id == ModuleId::X) return std::make_unique<XModule> (apvts);` here.
    return std::make_unique<UnimplementedModule> (id);
}

std::vector<std::unique_ptr<ProcessorModule>> createDefaultModules (juce::AudioProcessorValueTreeState& apvts)
{
    std::vector<std::unique_ptr<ProcessorModule>> modules;
    modules.reserve (kProcessingOrder.size());

    for (auto id : kProcessingOrder)
        modules.push_back (createModule (id, apvts));

    return modules;
}
} // namespace vox

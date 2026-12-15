#include "Modules/ModuleFactory.h"
#include "Modules/CoreToneModule.h"

namespace vox
{
std::unique_ptr<ProcessorModule> createModule (ModuleId id, juce::AudioProcessorValueTreeState& apvts)
{
    if (id == ModuleId::Preamp || id == ModuleId::Eq ||
        id == ModuleId::Saturation || id == ModuleId::Air)
        return std::make_unique<CoreToneModule> (id, apvts);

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

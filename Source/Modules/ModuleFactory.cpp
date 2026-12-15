#include "Modules/ModuleFactory.h"
#include "Modules/CoreToneModule.h"
#include "Modules/UtilityDspModule.h"
#include "Modules/PitchModule.h"
#include "Modules/AnalyzerModule.h"

namespace vox
{
std::unique_ptr<ProcessorModule> createModule (ModuleId id, juce::AudioProcessorValueTreeState& apvts)
{
    if (id == ModuleId::Preamp || id == ModuleId::Eq ||
        id == ModuleId::Saturation || id == ModuleId::Air)
        return std::make_unique<CoreToneModule> (id, apvts);

    if (id == ModuleId::Tune || id == ModuleId::Harmony)
        return std::make_unique<PitchModule> (id, apvts);

    if (id == ModuleId::Analyzer)
        return std::make_unique<AnalyzerModule> (apvts);

    if (id == ModuleId::Dynamics || id == ModuleId::DeEsser ||
        id == ModuleId::Space || id == ModuleId::Fx)
        return std::make_unique<UtilityDspModule> (id, apvts);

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

#pragma once
#include <memory>
#include <vector>
#include "Modules/ProcessorModule.h"

namespace vox
{
/** Owns the modules and runs them in order. The module set is fixed after construction,
    so process() never allocates or locks. */
class ModuleChain
{
public:
    explicit ModuleChain (std::vector<std::unique_ptr<ProcessorModule>> modulesInOrder);

    void prepare (const ProcessSetup& setup);
    void reset() noexcept;
    void process (juce::AudioBuffer<float>& buffer, const BlockContext& context) noexcept;

    /** Sum of the modules' latencies (serial chain). */
    int getTotalLatencySamples() const noexcept;

    size_t size() const noexcept                           { return modules.size(); }
    const ProcessorModule& operator[] (size_t i) const     { return *modules[i]; }
    const ProcessorModule* find (ModuleId id) const noexcept;
    int countImplemented() const noexcept;

private:
    std::vector<std::unique_ptr<ProcessorModule>> modules;
};
} // namespace vox

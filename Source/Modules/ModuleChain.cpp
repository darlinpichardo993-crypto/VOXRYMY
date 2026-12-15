#include "Modules/ModuleChain.h"

namespace vox
{
ModuleChain::ModuleChain (std::vector<std::unique_ptr<ProcessorModule>> modulesInOrder)
    : modules (std::move (modulesInOrder))
{
}

void ModuleChain::prepare (const ProcessSetup& setup)
{
    for (auto& m : modules)
    {
        m->prepare (setup);
        m->reset();
    }
}

void ModuleChain::reset() noexcept
{
    for (auto& m : modules)
        m->reset();
}

void ModuleChain::process (juce::AudioBuffer<float>& buffer, const BlockContext& context) noexcept
{
    for (auto& m : modules)
        m->process (buffer, context);
}

int ModuleChain::getTotalLatencySamples() const noexcept
{
    int total = 0;

    for (auto& m : modules)
        total += m->getLatencySamples();

    return total;
}

const ProcessorModule* ModuleChain::find (ModuleId id) const noexcept
{
    for (auto& m : modules)
        if (m->id() == id)
            return m.get();

    return nullptr;
}

int ModuleChain::countImplemented() const noexcept
{
    int n = 0;

    for (auto& m : modules)
        n += m->isImplemented() ? 1 : 0;

    return n;
}
} // namespace vox

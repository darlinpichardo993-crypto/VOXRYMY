#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Modules/ModuleChain.h"

namespace vox
{
/** Read-only list of the eleven modules with their real implementation status.
    It is an information display, not a control. */
class ChainStatusPanel final : public juce::Component
{
public:
    explicit ChainStatusPanel (const ModuleChain& chainToShow) : chain (chainToShow) {}
    void paint (juce::Graphics&) override;

private:
    const ModuleChain& chain;
};
} // namespace vox

#include "PluginProcessor/VoxymyProcessor.h"

// Entry point the VST3 wrapper calls to create a plugin instance.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new vox::VoxymyProcessor();
}

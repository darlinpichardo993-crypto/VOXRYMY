#include "Parameters/StateSerializer.h"
#include "Utilities/Version.h"
#include <cmath>

namespace vox::state
{
namespace
{
const juce::Identifier kParamType ("PARAM");   // child type used by juce::AudioProcessorValueTreeState
const juce::Identifier kIdProp    ("id");
const juce::Identifier kValueProp ("value");
}

juce::ValueTree createStateTree (juce::AudioProcessorValueTreeState& apvts)
{
    auto tree = apvts.copyState();
    tree.setProperty (kPropStateVersion, kStateVersion, nullptr);
    return tree;
}

void toBinary (juce::AudioProcessorValueTreeState& apvts, juce::MemoryBlock& destination)
{
    if (auto xml = createStateTree (apvts).createXml())
        juce::AudioProcessor::copyXmlToBinary (*xml, destination);
}

void migrate (juce::ValueTree& tree, int fromVersion)
{
    // Version 0 (no version property) -> 1: identical layout, nothing to convert.
    // Future format changes add `if (fromVersion < N) { ... }` steps here.
    juce::ignoreUnused (fromVersion);
    tree.setProperty (kPropStateVersion, kStateVersion, nullptr);
}

RestoreResult restoreFromTree (juce::AudioProcessorValueTreeState& apvts, const juce::ValueTree& tree)
{
    if (! tree.isValid() || tree.getType() != apvts.state.getType())
        return RestoreResult::InvalidData;

    const int version = (int) tree.getProperty (kPropStateVersion, 0);
    auto migrated = tree.createCopy();
    migrate (migrated, version);

    // Start from the current tree (it contains every parameter node) and reset all to defaults.
    auto result = apvts.copyState();

    for (int i = 0; i < result.getNumChildren(); ++i)
    {
        auto child = result.getChild (i);

        if (auto* p = apvts.getParameter (child[kIdProp].toString()))
            child.setProperty (kValueProp, p->convertFrom0to1 (p->getDefaultValue()), nullptr);
    }

    // Overlay the saved values, validating each one.
    for (int i = 0; i < migrated.getNumChildren(); ++i)
    {
        const auto saved = migrated.getChild (i);

        if (! saved.hasType (kParamType) || ! saved.hasProperty (kValueProp))
            continue;

        auto* p = apvts.getParameter (saved[kIdProp].toString());

        if (p == nullptr)
            continue; // unknown ID (e.g. written by a newer version)

        const auto text = saved[kValueProp].toString().trim();

        if (text.isEmpty() || ! text.containsAnyOf ("0123456789"))
            continue; // not numeric -> default

        const double value = text.getDoubleValue();

        if (! std::isfinite (value))
            continue;

        auto target = result.getChildWithProperty (kIdProp, saved[kIdProp]);

        if (target.isValid())
            target.setProperty (kValueProp, p->getNormalisableRange().snapToLegalValue ((float) value), nullptr);
    }

    // Non-parameter properties.
    result.setProperty (kPropStateVersion, kStateVersion, nullptr);

    for (const char* key : { kPropUiWidth, kPropUiHeight })
    {
        const int v = (int) migrated.getProperty (key, 0);

        if (v >= 200 && v <= 4000)
            result.setProperty (key, v, nullptr);
        else
            result.removeProperty (key, nullptr);
    }

    apvts.replaceState (result);

    return version > kStateVersion ? RestoreResult::OkNewerVersion : RestoreResult::Ok;
}

RestoreResult restoreFromBinary (juce::AudioProcessorValueTreeState& apvts, const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return RestoreResult::InvalidData;

    const auto xml = juce::AudioProcessor::getXmlFromBinary (data, sizeInBytes);

    if (xml == nullptr)
        return RestoreResult::InvalidData;

    return restoreFromTree (apvts, juce::ValueTree::fromXml (*xml));
}
} // namespace vox::state

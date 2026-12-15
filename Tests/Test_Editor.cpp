// GUI smoke test. Needs a display: skipped on Linux when DISPLAY is not set (CI uses xvfb).
#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include "Harness/ProcessorRunner.h"
#include "Parameters/StateSerializer.h"
#include "PluginEditor/VoxymyEditor.h"
#include "PluginProcessor/VoxymyProcessor.h"

using namespace vox;

TEST_CASE ("Editor opens, runs its timer, resizes and persists its size", "[gui]")
{
#if JUCE_LINUX
    if (std::getenv ("DISPLAY") == nullptr)
        SKIP ("no X display available");
#endif

    VoxymyProcessor p;
    test::prepare (p, 48000.0, 512);

    juce::MemoryBlock blob;
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        REQUIRE (editor != nullptr);
        CHECK (editor->getWidth() == VoxymyEditor::kDefaultWidth);
        CHECK (editor->getHeight() == VoxymyEditor::kDefaultHeight);

        juce::MessageManager::getInstance()->runDispatchLoopUntil (150);

        editor->setSize (950, 575);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

        // Moving the bound controls changes the real parameters.
        auto* gain = p.apvts.getParameter ("global_input_gain");
        gain->setValueNotifyingHost (gain->convertTo0to1 (5.0f));
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50);

        p.getStateInformation (blob);
    }

    VoxymyProcessor restored;
    restored.setStateInformation (blob.getData(), (int) blob.getSize());
    std::unique_ptr<juce::AudioProcessorEditor> editor (restored.createEditor());
    CHECK (editor->getWidth() == 950);
    CHECK (editor->getHeight() == 575);
}

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "GUI/ModuleControlPanel.h"
#include "GUI/AnalyzerView.h"
#include "GUI/KnobWithLabel.h"
#include "GUI/LevelMeter.h"
#include "GUI/VoxymyLookAndFeel.h"

namespace vox
{
class VoxymyProcessor;

/** Stage 0 editor. Every control shown is bound to a working parameter (input/output
    gain, bypass); meters and the latency read-out show real measurements. */
class VoxymyEditor final : public juce::AudioProcessorEditor,
                           private juce::Timer
{
public:
    explicit VoxymyEditor (VoxymyProcessor&);
    ~VoxymyEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int kDefaultWidth = 1800;
    static constexpr int kDefaultHeight = 1100;

private:
    void timerCallback() override;

    VoxymyProcessor& processor;
    VoxymyLookAndFeel lookAndFeel;

    KnobWithLabel inputKnob, outputKnob;
    juce::ToggleButton bypassButton { "BYPASS" };
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAttachment;

    LevelMeter inputMeterL, inputMeterR, outputMeterL, outputMeterR;
    ModuleControlPanel modulePanel;
    AnalyzerView analyzerView;
    juce::Label latencyLabel, footerLabel;

    juce::ComponentBoundsConstrainer constrainer;
    bool constructing = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxymyEditor)
};
} // namespace vox

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace vox
{
class VoxymyLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    VoxymyLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};
} // namespace vox

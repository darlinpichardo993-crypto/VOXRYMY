#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace vox
{
/** Vertical peak meter, -60 .. 0 dBFS, with ballistic fall-back and a clip indicator (click to clear). */
class LevelMeter final : public juce::Component
{
public:
    /** Feed the peak (linear) measured since the previous call; called at ~30 Hz from the GUI timer. */
    void pushPeak (float linearPeak) noexcept;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { clipped = false; repaint(); }

    float getDisplayedDb() const noexcept { return displayedDb; }
    bool isClipping() const noexcept { return clipped; }

private:
    static constexpr float kFloorDb = -60.0f;
    static constexpr float kFallDbPerTick = 0.9f;

    float displayedDb = kFloorDb;
    bool clipped = false;
};
} // namespace vox

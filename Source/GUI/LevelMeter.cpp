#include "GUI/LevelMeter.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include "GUI/Theme.h"

namespace vox
{
void LevelMeter::pushPeak (float linearPeak) noexcept
{
    const float db = juce::Decibels::gainToDecibels (linearPeak, kFloorDb);
    const float next = db > displayedDb ? db : juce::jmax (kFloorDb, displayedDb - kFallDbPerTick);

    if (db >= 0.0f)
        clipped = true;

    if (std::abs (next - displayedDb) > 0.01f)
    {
        displayedDb = next;
        repaint();
    }
}

void LevelMeter::paint (juce::Graphics& g)
{
    using namespace theme;

    const auto area = getLocalBounds().toFloat();
    g.setColour (navy900);
    g.fillRoundedRectangle (area, 3.0f);
    g.setColour (border);
    g.drawRoundedRectangle (area.reduced (0.5f), 3.0f, 1.0f);

    const auto inner = area.reduced (2.0f);
    const float proportion = juce::jlimit (0.0f, 1.0f, (displayedDb - kFloorDb) / -kFloorDb);
    auto bar = inner.withTop (inner.getBottom() - inner.getHeight() * proportion);

    g.setGradientFill (juce::ColourGradient (accentDim, inner.getBottomLeft(), silverHi, inner.getTopLeft(), false));
    g.fillRoundedRectangle (bar, 2.0f);

    g.setColour (navy950.withAlpha (0.55f));

    for (float db = -6.0f; db > kFloorDb; db -= 6.0f)
    {
        const float y = inner.getBottom() - inner.getHeight() * (db - kFloorDb) / -kFloorDb;
        g.drawHorizontalLine ((int) y, inner.getX(), inner.getRight());
    }

    if (clipped)
    {
        g.setColour (clip);
        g.fillRoundedRectangle (inner.withHeight (juce::jmax (3.0f, inner.getHeight() * 0.025f)), 1.5f);
    }
}
} // namespace vox

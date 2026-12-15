#include "GUI/LogoMark.h"
#include "GUI/Theme.h"

namespace vox
{
void drawLogoMark (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto a = area.getWidth() < area.getHeight() ? area.withSizeKeepingCentre (area.getWidth(), area.getWidth())
                                                       : area.withSizeKeepingCentre (area.getHeight(), area.getHeight());
    auto P = [&a] (float x, float y) { return juce::Point<float> (a.getX() + x * a.getWidth(), a.getY() + y * a.getHeight()); };

    const float stroke = a.getWidth() * 0.13f;

    juce::Path v;
    v.startNewSubPath (P (0.10f, 0.14f));
    v.lineTo (P (0.50f, 0.86f));
    v.lineTo (P (0.90f, 0.14f));

    g.setGradientFill (juce::ColourGradient (theme::silverHi, P (0.5f, 0.1f), theme::silverLo, P (0.5f, 0.9f), false));
    g.strokePath (v, juce::PathStrokeType (stroke, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));

    juce::Path wave;
    const int steps = 48;

    for (int i = 0; i <= steps; ++i)
    {
        const float t = (float) i / (float) steps;
        const float y = 0.50f - 0.16f * std::sin (t * juce::MathConstants<float>::twoPi * 2.0f);
        const auto p = P (0.04f + 0.92f * t, y);

        if (i == 0) wave.startNewSubPath (p); else wave.lineTo (p);
    }

    g.setColour (theme::accent);
    g.strokePath (wave, juce::PathStrokeType (a.getWidth() * 0.045f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
} // namespace vox

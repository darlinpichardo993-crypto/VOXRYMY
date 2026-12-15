#include "GUI/ChainStatusPanel.h"
#include "GUI/Theme.h"

namespace vox
{
void ChainStatusPanel::paint (juce::Graphics& g)
{
    using namespace theme;

    const auto area = getLocalBounds().toFloat();
    g.setColour (navy800);
    g.fillRoundedRectangle (area, 8.0f);
    g.setColour (border);
    g.drawRoundedRectangle (area.reduced (0.5f), 8.0f, 1.0f);

    auto inner = area.reduced (area.getWidth() * 0.04f, area.getHeight() * 0.03f);
    const float rowHeight = inner.getHeight() / (float) (chain.size() + 1);

    auto header = inner.removeFromTop (rowHeight);
    g.setColour (silverMid);
    g.setFont (font (rowHeight * 0.52f, true));
    g.drawText ("SIGNAL CHAIN", header, juce::Justification::centredLeft, false);
    g.setColour (textDim);
    g.setFont (font (rowHeight * 0.40f));
    g.drawText ("MODULE STATUS", header, juce::Justification::centredRight, false);

    for (size_t i = 0; i < chain.size(); ++i)
    {
        const auto& m = chain[i];
        auto row = inner.removeFromTop (rowHeight);
        g.setColour (border.withAlpha (0.6f));
        g.drawHorizontalLine ((int) row.getY(), row.getX(), row.getRight());

        const float led = rowHeight * 0.28f;
        const auto ledArea = juce::Rectangle<float> (led, led).withCentre ({ row.getX() + led, row.getCentreY() });
        g.setColour (m.isImplemented() ? accent : navy600);
        g.fillEllipse (ledArea);

        row.removeFromLeft (led * 2.6f);
        g.setColour (m.isImplemented() ? text : textDim);
        g.setFont (font (rowHeight * 0.46f, true));
        g.drawText (m.name(), row, juce::Justification::centredLeft, false);

        g.setFont (font (rowHeight * 0.38f));
        g.setColour (m.isImplemented() ? accent : textDim);
        g.drawText (m.isImplemented() ? juce::String ("ACTIVE")
                                      : "NOT IMPLEMENTED - STAGE " + juce::String (plannedStage (m.id())),
                    row, juce::Justification::centredRight, false);
    }
}
} // namespace vox

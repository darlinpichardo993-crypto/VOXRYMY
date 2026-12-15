#include "GUI/VoxymyLookAndFeel.h"
#include "GUI/Theme.h"

namespace vox
{
VoxymyLookAndFeel::VoxymyLookAndFeel()
{
    using namespace theme;
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxBackgroundColourId, navy900);
    setColour (juce::Slider::textBoxOutlineColourId, border);
    setColour (juce::Slider::textBoxHighlightColourId, accentDim);
    setColour (juce::Label::textColourId, text);
    setColour (juce::TextEditor::backgroundColourId, navy900);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::highlightColourId, accentDim);
    setColour (juce::CaretComponent::caretColourId, accent);
}

void VoxymyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float pos, float startAngle, float endAngle, juce::Slider& slider)
{
    using namespace theme;

    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto centre = bounds.getCentre();
    const float radius = diameter * 0.5f;
    const float trackWidth = juce::jmax (2.5f, radius * 0.11f);
    const float arcRadius = radius - trackWidth * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (navy600);
    g.strokePath (track, juce::PathStrokeType (trackWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Bipolar controls (range spans zero) draw their arc from the zero position.
    float arcFrom = startAngle;

    if (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0)
        arcFrom = startAngle + (float) slider.valueToProportionOfLength (0.0) * (endAngle - startAngle);

    const float a0 = juce::jmin (arcFrom, angle), a1 = juce::jmax (arcFrom, angle);

    if (a1 - a0 > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, a0, a1, true);
        g.setColour (accent);
        g.strokePath (value, juce::PathStrokeType (trackWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float bodyRadius = radius * 0.70f;
    const auto body = juce::Rectangle<float> (bodyRadius * 2.0f, bodyRadius * 2.0f).withCentre (centre);

    g.setColour (navy950.withAlpha (0.8f));
    g.fillEllipse (body.translated (0.0f, bodyRadius * 0.08f).expanded (1.0f));

    g.setGradientFill (juce::ColourGradient (silverHi, centre.x - bodyRadius * 0.4f, centre.y - bodyRadius * 0.7f,
                                             silverLo, centre.x + bodyRadius * 0.5f, centre.y + bodyRadius * 0.9f, false));
    g.fillEllipse (body);
    g.setColour (silverLo.darker (0.4f));
    g.drawEllipse (body, 1.0f);

    const auto inner = centre.getPointOnCircumference (bodyRadius * 0.28f, angle);
    const auto outer = centre.getPointOnCircumference (bodyRadius * 0.88f, angle);
    g.setColour (navy800);
    g.drawLine (juce::Line<float> (inner, outer), juce::jmax (2.0f, radius * 0.07f));
}

void VoxymyLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool)
{
    using namespace theme;

    const auto area = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = button.getToggleState();
    const auto fill = on ? warn : (highlighted ? navy600 : navy700);

    g.setColour (fill);
    g.fillRoundedRectangle (area, area.getHeight() * 0.5f);
    g.setColour (on ? warn.brighter (0.3f) : border);
    g.drawRoundedRectangle (area, area.getHeight() * 0.5f, 1.0f);

    g.setColour (on ? navy950 : text);
    g.setFont (font (area.getHeight() * 0.48f, true));
    g.drawText (button.getButtonText(), area, juce::Justification::centred, false);
}
} // namespace vox

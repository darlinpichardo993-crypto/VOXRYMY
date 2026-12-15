#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "GUI/Theme.h"

namespace vox
{
/** A rotary slider with a caption, bound to one parameter through a SliderAttachment. */
class KnobWithLabel final : public juce::Component
{
public:
    KnobWithLabel (juce::AudioProcessorValueTreeState& apvts, const char* parameterId,
                   const juce::String& captionText, const juce::String& unitSuffix)
    {
        caption.setText (captionText, juce::dontSendNotification);
        caption.setJustificationType (juce::Justification::centred);
        caption.setColour (juce::Label::textColourId, theme::textDim);
        addAndMakeVisible (caption);

        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 20);
        slider.setTextValueSuffix (unitSuffix);
        slider.setNumDecimalPlacesToDisplay (1);
        addAndMakeVisible (slider);

        if (auto* p = apvts.getParameter (parameterId))
            slider.setDoubleClickReturnValue (true, (double) p->convertFrom0to1 (p->getDefaultValue()));

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, parameterId, slider);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        const int captionHeight = juce::jmax (12, (int) (getHeight() * 0.1f));
        caption.setBounds (area.removeFromTop (captionHeight));
        caption.setFont (theme::font ((float) captionHeight * 0.85f, true));
        slider.setBounds (area);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmax (56, getWidth() - 8),
                                juce::jmax (16, (int) (getHeight() * 0.1f)));
    }

    juce::Slider slider;

private:
    juce::Label caption;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};
} // namespace vox

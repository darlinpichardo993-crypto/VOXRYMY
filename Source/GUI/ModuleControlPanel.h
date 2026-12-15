#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>
#include "GUI/Theme.h"

namespace vox
{
/** Interactive APVTS-backed module browser. Every control is attached to the
    processor parameter; this component contains no decorative/fake controls. */
class ModuleControlPanel final : public juce::Component
{
public:
    ModuleControlPanel (juce::AudioProcessor& owner, juce::AudioProcessorValueTreeState& state) : audioProcessor (owner), apvts (state)
    {
        static const char* names[] = { "TUNE", "HARMONY", "PREAMP", "EQ", "DYNAMICS",
            "DE-ESSER", "SATURATION", "AIR", "SPACE", "FX", "ANALYZER" };
        for (int i = 0; i < 11; ++i)
        {
            auto b = std::make_unique<juce::TextButton> (names[i]);
            b->setClickingTogglesState (true);
            b->onClick = [this, i] { selectModule (i); };
            addAndMakeVisible (*b);
            moduleButtons.push_back (std::move (b));
        }
        viewport.setViewedComponent (&content, false);
        viewport.setScrollBarsShown (true, false);
        addAndMakeVisible (viewport);
        selectModule (0);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (8);
        auto nav = area.removeFromTop (34);
        const int buttonWidth = nav.getWidth() / (int) moduleButtons.size();
        for (auto& b : moduleButtons) b->setBounds (nav.removeFromLeft (buttonWidth).reduced (1, 1));
        area.removeFromTop (8);
        viewport.setBounds (area);
        const int columns = area.getWidth() >= 620 ? 3 : 2;
        const int cellW = juce::jmax (1, area.getWidth() / columns);
        const int cellH = 104;
        const int rows = (int) (controls.size() + (size_t) columns - 1) / columns;
        content.setSize (area.getWidth(), juce::jmax (area.getHeight(), rows * cellH));
        for (size_t i = 0; i < controls.size(); ++i)
        {
            const int row = (int) i / columns;
            const int col = (int) i % columns;
            controls[i]->setBounds (col * cellW + 3, row * cellH + 3, cellW - 6, cellH - 6);
        }
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (theme::navy800);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
        g.setColour (theme::border);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 8.0f, 1.0f);
    }

private:
    struct Control final : juce::Component
    {
        Control (juce::AudioProcessorValueTreeState& state, juce::RangedAudioParameter& p)
            : apvts (state), parameter (p), id (p.paramID.getParamID())
        {
            title.setText (p.getName (64), juce::dontSendNotification);
            title.setColour (juce::Label::textColourId, theme::silverHi);
            title.setFont (theme::font (12.0f, true));
            addAndMakeVisible (title);

            if (dynamic_cast<juce::AudioParameterBool*> (&p) != nullptr)
            {
                toggle.setButtonText (p.getName (32));
                addAndMakeVisible (toggle);
                buttonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, id, toggle);
            }
            else if (dynamic_cast<juce::AudioParameterChoice*> (&p) != nullptr)
            {
                if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (&p))
                    for (int i = 0; i < cp->choices.size(); ++i)
                        choice.addItem (cp->choices[i], i + 1);
                addAndMakeVisible (choice);
                choice.setColour (juce::ComboBox::backgroundColourId, theme::navy950);
                choice.setColour (juce::ComboBox::textColourId, theme::silverHi);
                choiceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, id, choice);
            }
            else
            {
                slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                            juce::MathConstants<float>::pi * 2.75f, true);
                slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
                slider.setColour (juce::Slider::textBoxTextColourId, theme::silverHi);
                addAndMakeVisible (slider);
                sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
            }
        }

        void resized() override
        {
            auto r = getLocalBounds().reduced (5);
            title.setBounds (r.removeFromTop (20));
            if (buttonAttachment) toggle.setBounds (r.removeFromTop (38));
            else if (choiceAttachment) choice.setBounds (r.removeFromTop (32).reduced (2, 2));
            else slider.setBounds (r);
        }

        juce::AudioProcessorValueTreeState& apvts;
        juce::RangedAudioParameter& parameter;
        juce::String id;
        juce::Label title;
        juce::Slider slider;
        juce::ComboBox choice;
        juce::ToggleButton toggle;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> choiceAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttachment;
    };

    static bool belongsTo (const juce::String& id, int module)
    {
        switch (module)
        {
            case 0: return id.startsWith ("tune_");
            case 1: return id.startsWith ("harm_");
            case 2: return id.startsWith ("preamp_");
            case 3: return id.startsWith ("eq_");
            case 4: return id.startsWith ("dyn_") || id.startsWith ("comp_") || id.startsWith ("gate_") || id.startsWith ("trans_");
            case 5: return id.startsWith ("deess_");
            case 6: return id.startsWith ("sat_");
            case 7: return id.startsWith ("air_");
            case 8: return id.startsWith ("space_") || id.startsWith ("reverb_") || id.startsWith ("delay_") || id.startsWith ("duck_");
            case 9: return id.startsWith ("fx_") || id.startsWith ("chorus_") || id.startsWith ("doubler_") || id.startsWith ("telephone_") || id.startsWith ("radio_") || id.startsWith ("formant_");
            case 10: return id.startsWith ("analyzer_");
            default: return false;
        }
    }

    void selectModule (int index)
    {
        selected = index;
        for (int i = 0; i < (int) moduleButtons.size(); ++i)
            moduleButtons[(size_t) i]->setToggleState (i == selected, juce::dontSendNotification);

        controls.clear();
        for (auto* base : audioProcessor.getParameters())
            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base))
                if (belongsTo (p->paramID.getParamID(), selected))
                {
                    auto c = std::make_unique<Control> (apvts, *p);
                    content.addAndMakeVisible (*c);
                    controls.push_back (std::move (c));
                }
        resized();
        repaint();
    }

    juce::AudioProcessor& audioProcessor;
    juce::AudioProcessorValueTreeState& apvts;
    juce::Component content;
    juce::Viewport viewport;
    std::vector<std::unique_ptr<juce::TextButton>> moduleButtons;
    std::vector<std::unique_ptr<Control>> controls;
    int selected = -1;
};
} // namespace vox

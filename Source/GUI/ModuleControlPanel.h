#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>
#include "GUI/Theme.h"

namespace vox
{
class ModuleControlPanel final : public juce::Component
{
    struct ParameterControl final : juce::Component
    {
        ParameterControl (juce::AudioProcessorValueTreeState& state, juce::RangedAudioParameter& p)
            : id (p.paramID.getParamID())
        {
            name.setText (p.getName (48), juce::dontSendNotification);
            name.setColour (juce::Label::textColourId, theme::silverMid);
            name.setFont (theme::font (11.0f, true));
            addAndMakeVisible (name);

            if (dynamic_cast<juce::AudioParameterBool*> (&p) != nullptr)
            {
                toggle.setButtonText ("ON");
                addAndMakeVisible (toggle);
                buttonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, id, toggle);
            }
            else if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (&p))
            {
                for (int i = 0; i < cp->choices.size(); ++i) combo.addItem (cp->choices[i], i + 1);
                combo.setColour (juce::ComboBox::backgroundColourId, theme::navy950);
                combo.setColour (juce::ComboBox::textColourId, theme::silverHi);
                addAndMakeVisible (combo);
                comboAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, id, combo);
            }
            else
            {
                slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                            juce::MathConstants<float>::pi * 2.75f, true);
                slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 17);
                slider.setColour (juce::Slider::trackColourId, theme::accent);
                slider.setColour (juce::Slider::thumbColourId, theme::silverHi);
                slider.setColour (juce::Slider::textBoxTextColourId, theme::silverHi);
                slider.setColour (juce::Slider::textBoxBackgroundColourId, theme::navy950);
                addAndMakeVisible (slider);
                sliderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
            }
        }
        void resized() override
        {
            auto r = getLocalBounds().reduced (3, 2);
            name.setJustificationType (juce::Justification::centred);
            name.setBounds (r.removeFromTop (23));
            if (buttonAttachment) toggle.setBounds (r.reduced (5, 8));
            else if (comboAttachment) combo.setBounds (r.reduced (2, 9));
            else slider.setBounds (r.reduced (2, 0));
        }
        juce::String id;
        juce::Label name;
        juce::Slider slider;
        juce::ComboBox combo;
        juce::ToggleButton toggle;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttachment;
    };

    struct ModuleCard final : juce::Component
    {
        ModuleCard (juce::AudioProcessor& processor, juce::AudioProcessorValueTreeState& state,
                    juce::String titleText, juce::StringArray prefixes)
            : titleText (std::move (titleText)), viewport(), content()
        {
            title.setText (this->titleText, juce::dontSendNotification);
            title.setColour (juce::Label::textColourId, theme::silverHi);
            title.setFont (theme::font (14.0f, true));
            addAndMakeVisible (title);
            viewport.setViewedComponent (&content, false);
            viewport.setScrollBarsShown (true, false);
            addAndMakeVisible (viewport);

            for (auto* base : processor.getParameters())
                if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base))
                {
                    const auto pid = p->paramID.getParamID();
                    bool match = false;
                    for (const auto& prefix : prefixes)
                        if (pid.startsWith (prefix)) { match = true; break; }
                    if (match)
                    {
                        auto control = std::make_unique<ParameterControl> (state, *p);
                        content.addAndMakeVisible (*control);
                        controls.push_back (std::move (control));
                    }
                }
        }
        void resized() override
        {
            auto r = getLocalBounds().reduced (7);
            title.setBounds (r.removeFromTop (24));
            r.removeFromTop (3);
            viewport.setBounds (r);
            const int columns = 3;
            const int cellW = juce::jmax (1, r.getWidth() / columns);
            const int cellH = 76;
            const int rows = (int) (controls.size() + 2) / columns;
            content.setSize (r.getWidth(), juce::jmax (r.getHeight(), rows * cellH));
            for (size_t i = 0; i < controls.size(); ++i)
            {
                const int row = (int) i / columns;
                const int col = (int) i % columns;
                controls[i]->setBounds (col * cellW, row * cellH, cellW, cellH);
            }
        }
        void paint (juce::Graphics& g) override
        {
            auto bounds = getLocalBounds().toFloat();
            g.setColour (theme::navy800);
            g.fillRoundedRectangle (bounds, 7.0f);
            g.setColour (theme::border);
            g.drawRoundedRectangle (bounds.reduced (0.5f), 7.0f, 1.0f);
            g.setColour (theme::accent);
            g.fillRoundedRectangle (juce::Rectangle<float> (8.0f, 8.0f, 3.0f, 13.0f), 1.5f);
        }
        juce::String titleText;
        juce::Label title;
        juce::Component content;
        juce::Viewport viewport;
        std::vector<std::unique_ptr<ParameterControl>> controls;
    };

public:
    ModuleControlPanel (juce::AudioProcessor& processor, juce::AudioProcessorValueTreeState& state)
    {
        struct Spec { const char* title; const char* prefixes[6]; };
        const Spec specs[] = {
            { "VOXY TUNE",       { "tune_", nullptr } },
            { "VOXY HARMONY",    { "harm_", nullptr } },
            { "VOXY PREAMP",     { "preamp_", nullptr } },
            { "VOXY EQ",         { "eq_", nullptr } },
            { "VOXY DYNAMICS",   { "dyn_", "comp_", "gate_", "trans_", nullptr } },
            { "VOXY DE-ESSER",   { "deess_", nullptr } },
            { "VOXY SATURATION", { "sat_", nullptr } },
            { "VOXY AIR",        { "air_", nullptr } },
            { "VOXY SPACE",      { "space_", "reverb_", "delay_", "duck_", nullptr } },
            { "VOXY FX",         { "fx_", "chorus_", "doubler_", "telephone_", "radio_" } },
            { "VOXY ANALYZER",   { "analyzer_", nullptr } }
        };
        for (const auto& spec : specs)
        {
            juce::StringArray prefixes;
            for (auto* prefix : spec.prefixes) { if (prefix == nullptr) break; prefixes.add (prefix); }
            auto card = std::make_unique<ModuleCard> (processor, state, spec.title, prefixes);
            content.addAndMakeVisible (*card);
            cards.push_back (std::move (card));
        }
        viewport.setViewedComponent (&content, false);
        viewport.setScrollBarsShown (true, true);
        addAndMakeVisible (viewport);
    }

    void resized() override
    {
        viewport.setBounds (getLocalBounds().reduced (8));
        const int gap = 9;
        const int columns = getWidth() >= 1100 ? 4 : (getWidth() >= 760 ? 3 : 2);
        const int cardW = (viewport.getWidth() - gap * (columns - 1)) / columns;
        const int cardH = 205;
        const int rows = (int) (cards.size() + (size_t) columns - 1) / columns;
        content.setSize (viewport.getWidth(), rows * (cardH + gap));
        for (size_t i = 0; i < cards.size(); ++i)
        {
            const int row = (int) i / columns;
            const int col = (int) i % columns;
            cards[i]->setBounds (col * (cardW + gap), row * (cardH + gap), cardW, cardH);
        }
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (theme::navy900);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 9.0f);
    }
private:
    juce::Component content;
    juce::Viewport viewport;
    std::vector<std::unique_ptr<ModuleCard>> cards;
};
} // namespace vox

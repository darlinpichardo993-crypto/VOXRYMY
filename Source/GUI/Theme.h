#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace vox::theme
{
// VOXYMY identity: dark navy, electric blue accent, silver controls.
inline const juce::Colour navy950 { 0xff070b12 };
inline const juce::Colour navy900 { 0xff0b1220 };
inline const juce::Colour navy800 { 0xff101a36 };
inline const juce::Colour navy700 { 0xff172443 };
inline const juce::Colour navy600 { 0xff263657 };
inline const juce::Colour border  { 0xff34445f };
inline const juce::Colour accent  { 0xffe6bd55 };   // ORYMY gold
inline const juce::Colour accentDim { 0xff80652b };
inline const juce::Colour silverHi { 0xfff1eee5 };
inline const juce::Colour silverMid { 0xffc1c4cc };
inline const juce::Colour silverLo { 0xff858c9b };
inline const juce::Colour text    { 0xffe1e4eb };
inline const juce::Colour textDim { 0xff8792a5 };
inline const juce::Colour warn    { 0xffffb347 };
inline const juce::Colour clip    { 0xffff4d5e };

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (height).withStyle (bold ? "Bold" : "Regular"));
}
} // namespace vox::theme

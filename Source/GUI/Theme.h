#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace vox::theme
{
// VOXYMY identity: dark navy, electric blue accent, silver controls.
inline const juce::Colour navy950 { 0xff04070f };
inline const juce::Colour navy900 { 0xff070d1c };
inline const juce::Colour navy800 { 0xff0b1430 };
inline const juce::Colour navy700 { 0xff111e42 };
inline const juce::Colour navy600 { 0xff1a2c5a };
inline const juce::Colour border  { 0xff263d70 };
inline const juce::Colour accent  { 0xff2db4ff };   // electric blue
inline const juce::Colour accentDim { 0xff1a6c9e };
inline const juce::Colour silverHi { 0xfff1f4fa };
inline const juce::Colour silverMid { 0xffbcc4d4 };
inline const juce::Colour silverLo { 0xff7d879b };
inline const juce::Colour text    { 0xffd9e4f7 };
inline const juce::Colour textDim { 0xff7e90b4 };
inline const juce::Colour warn    { 0xffffb347 };
inline const juce::Colour clip    { 0xffff4d5e };

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (height).withStyle (bold ? "Bold" : "Regular"));
}
} // namespace vox::theme

#pragma once
#include <juce_core/juce_core.h>

namespace vox
{
/** Global latency/quality mode. Values are persisted as choice indices: never reorder. */
enum class LatencyMode : int
{
    Zero = 0,        // Voxy Tune disabled, no look-ahead anywhere
    Low = 1,         // short analysis windows, low latency
    HighQuality = 2  // long analysis windows, best quality
};

namespace choices
{
inline juce::StringArray latencyModes()   { return { "Zero Latency", "Low Latency", "High Quality" }; }
inline juce::StringArray keys()           { return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; }
inline juce::StringArray scales()         { return { "Chromatic", "Major", "Natural Minor", "Harmonic Minor",
                                                      "Pentatonic Major", "Pentatonic Minor", "Dorian", "Mixolydian" }; }
inline juce::StringArray vocalRanges()    { return { "Low", "Mid", "High" }; }
inline juce::StringArray harmonyModes()   { return { "Diatonic", "Chromatic" }; }
inline juce::StringArray harmonyIntervals() { return { "-Octave", "-7th", "-6th", "-5th", "-4th", "-3rd", "-2nd", "Unison",
                                                        "+2nd", "+3rd", "+4th", "+5th", "+6th", "+7th", "+Octave" }; }
inline juce::StringArray preampCharacters() { return { "Clean", "Warm", "Vintage", "Modern" }; }
inline juce::StringArray cutSlopes()      { return { "12 dB/oct", "24 dB/oct", "48 dB/oct" }; }
inline juce::StringArray deEssModes()     { return { "Wideband", "Split-band" }; }
inline juce::StringArray saturationTypes() { return { "Tape", "Tube" }; }
inline juce::StringArray reverbTypes()    { return { "Room", "Hall", "Plate" }; }
inline juce::StringArray delayDivisions() { return { "1/4", "1/8", "1/8 dotted", "1/8 triplet", "1/16" }; }
inline juce::StringArray analyzerSources() { return { "Input", "Output" }; }
} // namespace choices
} // namespace vox

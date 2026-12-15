#include "Parameters/ParameterLayout.h"
#include "Parameters/ParameterChoices.h"
#include "Parameters/ParameterIDs.h"
#include "Utilities/Version.h"

namespace vox
{
namespace
{
using FloatParam  = juce::AudioParameterFloat;
using BoolParam   = juce::AudioParameterBool;
using ChoiceParam = juce::AudioParameterChoice;
using Group       = juce::AudioProcessorParameterGroup;
using ParamPtr    = std::unique_ptr<juce::RangedAudioParameter>;

juce::ParameterID makeId (const char* id) { return juce::ParameterID { id, kParameterVersion }; }

/** Float parameter. `centre` > 0 skews the range so that value sits at the middle of the control. */
ParamPtr flt (const char* id, const char* name, float lo, float hi, float def,
              const char* unit, int decimals, float centre = 0.0f)
{
    juce::NormalisableRange<float> range (lo, hi);

    if (centre > 0.0f)
        range.setSkewForCentre (centre);

    const auto attrs = juce::AudioParameterFloatAttributes()
                           .withLabel (unit)
                           .withStringFromValueFunction ([decimals] (float v, int) { return juce::String (v, decimals); });

    return std::make_unique<FloatParam> (makeId (id), name, range, def, attrs);
}

ParamPtr db   (const char* id, const char* name, float lo, float hi, float def) { return flt (id, name, lo, hi, def, "dB", 1); }
ParamPtr pct  (const char* id, const char* name, float def)                      { return flt (id, name, 0.0f, 100.0f, def, "%", 0); }
ParamPtr bipct(const char* id, const char* name, float def)                      { return flt (id, name, -100.0f, 100.0f, def, "%", 0); }
ParamPtr hz   (const char* id, const char* name, float lo, float hi, float def, float centre)
                                                                                  { return flt (id, name, lo, hi, def, "Hz", 0, centre); }
ParamPtr ms   (const char* id, const char* name, float lo, float hi, float def, float centre)
                                                                                  { return flt (id, name, lo, hi, def, "ms", 1, centre); }
ParamPtr semi (const char* id, const char* name, float def)                      { return flt (id, name, -12.0f, 12.0f, def, "st", 1); }

ParamPtr boolean (const char* id, const char* name, bool def)
{
    return std::make_unique<BoolParam> (makeId (id), name, def);
}

ParamPtr choice (const char* id, const char* name, const juce::StringArray& items, int def)
{
    return std::make_unique<ChoiceParam> (makeId (id), name, items, def);
}

std::unique_ptr<Group> group (const char* id, const char* name)
{
    return std::make_unique<Group> (id, name, "|");
}

template <typename... Ps>
void fill (Group& g, Ps&&... ps)
{
    (g.addChild (std::forward<Ps> (ps)), ...);
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    {   // Global
        auto g = group ("global", "Global");
        fill (*g,
              boolean (pid::globalBypass, "Bypass", false),
              db (pid::globalInputGain,  "Input Gain",  -24.0f, 24.0f, 0.0f),
              db (pid::globalOutputGain, "Output Gain", -24.0f, 24.0f, 0.0f),
              choice (pid::globalLatencyMode, "Latency Mode", choices::latencyModes(), (int) LatencyMode::Low));
        layout.add (std::move (g));
    }

    {   // Voxy Tune
        auto g = group ("tune", "Voxy Tune");
        fill (*g,
              boolean (pid::tuneEnable, "Tune Enable", false),
              choice (pid::tuneKey,   "Tune Key",   choices::keys(),   0),
              choice (pid::tuneScale, "Tune Scale", choices::scales(), 0),
              ms (pid::tuneRetuneSpeed, "Retune Speed", 0.0f, 400.0f, 30.0f, 60.0f),
              pct (pid::tuneAmount,    "Tune Amount",   100.0f),
              pct (pid::tuneHumanize,  "Humanize",      0.0f),
              flt (pid::tuneVibratoDepth, "Vibrato Depth", 0.0f, 100.0f, 0.0f, "cents", 0),
              flt (pid::tuneVibratoRate,  "Vibrato Rate",  2.0f, 10.0f, 5.5f, "Hz", 1),
              choice (pid::tuneVocalRange, "Vocal Range", choices::vocalRanges(), 1));
        layout.add (std::move (g));
    }

    {   // Voxy Harmony
        auto g = group ("harmony", "Voxy Harmony");
        fill (*g,
              boolean (pid::harmEnable, "Harmony Enable", false),
              choice (pid::harmMode, "Harmony Mode", choices::harmonyModes(), 0),
              choice (pid::harmKey, "Harmony Key", choices::keys(), 0),
              choice (pid::harmScale, "Harmony Scale", choices::scales(), 0),
              boolean (pid::harmV1Enable, "Voice 1 Enable", false),
              choice (pid::harmV1Interval, "Voice 1 Interval", choices::harmonyIntervals(), 9),
              db (pid::harmV1Level, "Voice 1 Level", -60.0f, 6.0f, -6.0f),
              flt (pid::harmV1Pan, "Voice 1 Pan", -1.0f, 1.0f, -0.5f, "", 2),
              semi (pid::harmV1Formant, "Voice 1 Formant", 0.0f),
              boolean (pid::harmV2Enable, "Voice 2 Enable", false),
              choice (pid::harmV2Interval, "Voice 2 Interval", choices::harmonyIntervals(), 11),
              db (pid::harmV2Level, "Voice 2 Level", -60.0f, 6.0f, -6.0f),
              flt (pid::harmV2Pan, "Voice 2 Pan", -1.0f, 1.0f, 0.5f, "", 2),
              semi (pid::harmV2Formant, "Voice 2 Formant", 0.0f));
        layout.add (std::move (g));
    }

    {   // Voxy Preamp
        auto g = group ("preamp", "Voxy Preamp");
        fill (*g,
              boolean (pid::preampEnable, "Preamp Enable", false),
              db (pid::preampDrive, "Preamp Drive", 0.0f, 24.0f, 6.0f),
              choice (pid::preampCharacter, "Preamp Character", choices::preampCharacters(), 1),
              db (pid::preampOutput, "Preamp Output", -12.0f, 12.0f, 0.0f));
        layout.add (std::move (g));
    }

    {   // Voxy EQ
        auto g = group ("eq", "Voxy EQ");
        fill (*g,
              boolean (pid::eqEnable, "EQ Enable", false),
              boolean (pid::eqLowCutEnable, "Low Cut Enable", false),
              hz (pid::eqLowCutFreq, "Low Cut Freq", 20.0f, 400.0f, 80.0f, 80.0f),
              choice (pid::eqLowCutSlope, "Low Cut Slope", choices::cutSlopes(), 1),
              boolean (pid::eqHighCutEnable, "High Cut Enable", false),
              hz (pid::eqHighCutFreq, "High Cut Freq", 2000.0f, 20000.0f, 18000.0f, 8000.0f),
              choice (pid::eqHighCutSlope, "High Cut Slope", choices::cutSlopes(), 1),
              hz (pid::eqB1Freq, "Band 1 Freq (Low Shelf)", 20.0f, 2000.0f, 120.0f, 250.0f),
              db (pid::eqB1Gain, "Band 1 Gain", -18.0f, 18.0f, 0.0f),
              flt (pid::eqB1Q, "Band 1 Q", 0.2f, 10.0f, 0.7f, "", 2, 1.0f),
              hz (pid::eqB2Freq, "Band 2 Freq (Bell)", 100.0f, 8000.0f, 400.0f, 800.0f),
              db (pid::eqB2Gain, "Band 2 Gain", -18.0f, 18.0f, 0.0f),
              flt (pid::eqB2Q, "Band 2 Q", 0.2f, 10.0f, 1.0f, "", 2, 1.0f),
              hz (pid::eqB3Freq, "Band 3 Freq (Bell)", 500.0f, 12000.0f, 3000.0f, 3000.0f),
              db (pid::eqB3Gain, "Band 3 Gain", -18.0f, 18.0f, 0.0f),
              flt (pid::eqB3Q, "Band 3 Q", 0.2f, 10.0f, 1.0f, "", 2, 1.0f),
              hz (pid::eqB4Freq, "Band 4 Freq (High Shelf)", 2000.0f, 20000.0f, 10000.0f, 8000.0f),
              db (pid::eqB4Gain, "Band 4 Gain", -18.0f, 18.0f, 0.0f),
              flt (pid::eqB4Q, "Band 4 Q", 0.2f, 10.0f, 0.7f, "", 2, 1.0f));
        layout.add (std::move (g));
    }

    {   // Voxy Dynamics
        auto g = group ("dynamics", "Voxy Dynamics");
        fill (*g,
              boolean (pid::dynEnable, "Dynamics Enable", false),
              boolean (pid::compEnable, "Compressor Enable", false),
              db (pid::compThreshold, "Comp Threshold", -60.0f, 0.0f, -18.0f),
              flt (pid::compRatio, "Comp Ratio", 1.0f, 20.0f, 3.0f, ":1", 1, 4.0f),
              ms (pid::compAttack, "Comp Attack", 0.1f, 100.0f, 10.0f, 10.0f),
              ms (pid::compRelease, "Comp Release", 10.0f, 1000.0f, 120.0f, 150.0f),
              db (pid::compKnee, "Comp Knee", 0.0f, 24.0f, 6.0f),
              db (pid::compMakeup, "Comp Makeup", 0.0f, 24.0f, 0.0f),
              pct (pid::compMix, "Comp Mix", 100.0f),
              boolean (pid::gateEnable, "Gate Enable", false),
              db (pid::gateThreshold, "Gate Threshold", -90.0f, -10.0f, -60.0f),
              db (pid::gateRange, "Gate Range", -80.0f, 0.0f, -40.0f),
              ms (pid::gateAttack, "Gate Attack", 0.1f, 50.0f, 1.0f, 5.0f),
              ms (pid::gateRelease, "Gate Release", 5.0f, 500.0f, 80.0f, 80.0f),
              boolean (pid::transEnable, "Transient Enable", false),
              bipct (pid::transAttack, "Transient Attack", 0.0f),
              bipct (pid::transSustain, "Transient Sustain", 0.0f));
        layout.add (std::move (g));
    }

    {   // Voxy De-Esser
        auto g = group ("deesser", "Voxy De-Esser");
        fill (*g,
              boolean (pid::deessEnable, "De-Esser Enable", false),
              hz (pid::deessFreq, "De-Ess Frequency", 2000.0f, 12000.0f, 6500.0f, 6000.0f),
              db (pid::deessThreshold, "De-Ess Threshold", -60.0f, 0.0f, -30.0f),
              pct (pid::deessAmount, "De-Ess Amount", 50.0f),
              choice (pid::deessMode, "De-Ess Mode", choices::deEssModes(), 0),
              boolean (pid::deessListen, "De-Ess Listen", false));
        layout.add (std::move (g));
    }

    {   // Voxy Saturation
        auto g = group ("saturation", "Voxy Saturation");
        fill (*g,
              boolean (pid::satEnable, "Saturation Enable", false),
              choice (pid::satType, "Saturation Type", choices::saturationTypes(), 0),
              db (pid::satDrive, "Saturation Drive", 0.0f, 24.0f, 6.0f),
              bipct (pid::satTone, "Saturation Tone", 0.0f),
              pct (pid::satMix, "Saturation Mix", 50.0f),
              db (pid::satOutput, "Saturation Output", -12.0f, 12.0f, 0.0f));
        layout.add (std::move (g));
    }

    {   // Voxy Air
        auto g = group ("air", "Voxy Air");
        fill (*g,
              boolean (pid::airEnable, "Air Enable", false),
              pct (pid::airAmount, "Air Amount", 30.0f),
              hz (pid::airFrequency, "Air Frequency", 2000.0f, 20000.0f, 10000.0f, 8000.0f),
              pct (pid::airExciter, "Exciter", 0.0f),
              db (pid::airPresence, "Presence", -6.0f, 6.0f, 0.0f),
              db (pid::airBrightness, "Brightness", -6.0f, 6.0f, 0.0f));
        layout.add (std::move (g));
    }

    {   // Voxy Space
        auto g = group ("space", "Voxy Space");
        fill (*g,
              boolean (pid::spaceEnable, "Space Enable", false),
              boolean (pid::reverbEnable, "Reverb Enable", false),
              choice (pid::reverbType, "Reverb Type", choices::reverbTypes(), 1),
              flt (pid::reverbDecay, "Reverb Decay", 0.2f, 10.0f, 1.8f, "s", 2, 2.0f),
              ms (pid::reverbPredelay, "Reverb Pre-Delay", 0.0f, 200.0f, 20.0f, 40.0f),
              bipct (pid::reverbTone, "Reverb Tone", 0.0f),
              pct (pid::reverbMix, "Reverb Mix", 15.0f),
              boolean (pid::delayEnable, "Delay Enable", false),
              boolean (pid::delaySync, "Delay Tempo Sync", true),
              ms (pid::delayTime, "Delay Time", 10.0f, 2000.0f, 350.0f, 300.0f),
              choice (pid::delayDivision, "Delay Division", choices::delayDivisions(), 1),
              flt (pid::delayFeedback, "Delay Feedback", 0.0f, 95.0f, 30.0f, "%", 0),
              hz (pid::delayFilter, "Delay Filter", 500.0f, 16000.0f, 6000.0f, 4000.0f),
              boolean (pid::delayPingPong, "Delay Ping-Pong", false),
              pct (pid::delayMix, "Delay Mix", 15.0f),
              pct (pid::duckAmount, "Duck Amount", 0.0f),
              ms (pid::duckRelease, "Duck Release", 20.0f, 1000.0f, 200.0f, 200.0f));
        layout.add (std::move (g));
    }

    {   // Voxy FX
        auto g = group ("fx", "Voxy FX");
        fill (*g,
              boolean (pid::fxEnable, "FX Enable", false),
              boolean (pid::chorusEnable, "Chorus Enable", false),
              flt (pid::chorusRate, "Chorus Rate", 0.1f, 5.0f, 0.8f, "Hz", 2, 1.0f),
              pct (pid::chorusDepth, "Chorus Depth", 40.0f),
              pct (pid::chorusMix, "Chorus Mix", 30.0f),
              boolean (pid::doublerEnable, "Doubler Enable", false),
              pct (pid::doublerWidth, "Doubler Width", 60.0f),
              flt (pid::doublerDetune, "Doubler Detune", 0.0f, 30.0f, 8.0f, "cents", 1),
              pct (pid::doublerMix, "Doubler Mix", 40.0f),
              boolean (pid::telephoneEnable, "Telephone Enable", false),
              pct (pid::telephoneAmount, "Telephone Amount", 100.0f),
              boolean (pid::radioEnable, "Radio Enable", false),
              pct (pid::radioAmount, "Radio Amount", 100.0f),
              boolean (pid::formantEnable, "Formant Enable", false),
              semi (pid::formantShift, "Formant Shift", 0.0f));
        layout.add (std::move (g));
    }

    {   // Voxy Analyzer
        auto g = group ("analyzer", "Voxy Analyzer");
        fill (*g,
              boolean (pid::analyzerEnable, "Analyzer Enable", true),
              choice (pid::analyzerSource, "Analyzer Source", choices::analyzerSources(), 1));
        layout.add (std::move (g));
    }

    return layout;
}
} // namespace vox

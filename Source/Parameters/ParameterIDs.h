#pragma once

// Stable parameter IDs. RULES:
//  * An ID string is never changed or removed once released (host automation and
//    saved projects depend on it). Tests/data/parameter_ids.golden.txt enforces this.
//  * New parameters get new IDs and kParameterVersion-aware registration.
//  * Naming: <module>_<name>, lower-case, digits and underscores only.

namespace vox::pid
{
// ------------------------------------------------------------------ Global
inline constexpr const char* globalBypass       = "global_bypass";
inline constexpr const char* globalInputGain    = "global_input_gain";
inline constexpr const char* globalOutputGain   = "global_output_gain";
inline constexpr const char* globalLatencyMode  = "global_latency_mode";

// -------------------------------------------------------------- Voxy Tune
inline constexpr const char* tuneEnable         = "tune_enable";
inline constexpr const char* tuneKey            = "tune_key";
inline constexpr const char* tuneScale          = "tune_scale";
inline constexpr const char* tuneRetuneSpeed    = "tune_retune_speed";
inline constexpr const char* tuneAmount         = "tune_amount";
inline constexpr const char* tuneHumanize       = "tune_humanize";
inline constexpr const char* tuneVibratoDepth   = "tune_vibrato_depth";
inline constexpr const char* tuneVibratoRate    = "tune_vibrato_rate";
inline constexpr const char* tuneVocalRange     = "tune_vocal_range";

// ----------------------------------------------------------- Voxy Harmony
inline constexpr const char* harmEnable         = "harm_enable";
inline constexpr const char* harmMode           = "harm_mode";
inline constexpr const char* harmKey            = "harm_key";
inline constexpr const char* harmScale          = "harm_scale";
inline constexpr const char* harmV1Enable       = "harm_v1_enable";
inline constexpr const char* harmV1Interval     = "harm_v1_interval";
inline constexpr const char* harmV1Level        = "harm_v1_level";
inline constexpr const char* harmV1Pan          = "harm_v1_pan";
inline constexpr const char* harmV1Formant      = "harm_v1_formant";
inline constexpr const char* harmV2Enable       = "harm_v2_enable";
inline constexpr const char* harmV2Interval     = "harm_v2_interval";
inline constexpr const char* harmV2Level        = "harm_v2_level";
inline constexpr const char* harmV2Pan          = "harm_v2_pan";
inline constexpr const char* harmV2Formant      = "harm_v2_formant";

// ------------------------------------------------------------ Voxy Preamp
inline constexpr const char* preampEnable       = "preamp_enable";
inline constexpr const char* preampDrive        = "preamp_drive";
inline constexpr const char* preampCharacter    = "preamp_character";
inline constexpr const char* preampOutput       = "preamp_output";

// --------------------------------------------------------------- Voxy EQ
inline constexpr const char* eqEnable           = "eq_enable";
inline constexpr const char* eqLowCutEnable     = "eq_lowcut_enable";
inline constexpr const char* eqLowCutFreq       = "eq_lowcut_freq";
inline constexpr const char* eqLowCutSlope      = "eq_lowcut_slope";
inline constexpr const char* eqHighCutEnable    = "eq_highcut_enable";
inline constexpr const char* eqHighCutFreq      = "eq_highcut_freq";
inline constexpr const char* eqHighCutSlope     = "eq_highcut_slope";
inline constexpr const char* eqB1Freq           = "eq_b1_freq";
inline constexpr const char* eqB1Gain           = "eq_b1_gain";
inline constexpr const char* eqB1Q              = "eq_b1_q";
inline constexpr const char* eqB2Freq           = "eq_b2_freq";
inline constexpr const char* eqB2Gain           = "eq_b2_gain";
inline constexpr const char* eqB2Q              = "eq_b2_q";
inline constexpr const char* eqB3Freq           = "eq_b3_freq";
inline constexpr const char* eqB3Gain           = "eq_b3_gain";
inline constexpr const char* eqB3Q              = "eq_b3_q";
inline constexpr const char* eqB4Freq           = "eq_b4_freq";
inline constexpr const char* eqB4Gain           = "eq_b4_gain";
inline constexpr const char* eqB4Q              = "eq_b4_q";

// ------------------------------------------------------- Voxy Dynamics
inline constexpr const char* dynEnable          = "dyn_enable";
inline constexpr const char* compEnable         = "comp_enable";
inline constexpr const char* compThreshold      = "comp_threshold";
inline constexpr const char* compRatio          = "comp_ratio";
inline constexpr const char* compAttack         = "comp_attack";
inline constexpr const char* compRelease        = "comp_release";
inline constexpr const char* compKnee           = "comp_knee";
inline constexpr const char* compMakeup         = "comp_makeup";
inline constexpr const char* compMix            = "comp_mix";
inline constexpr const char* gateEnable         = "gate_enable";
inline constexpr const char* gateThreshold      = "gate_threshold";
inline constexpr const char* gateRange          = "gate_range";
inline constexpr const char* gateAttack         = "gate_attack";
inline constexpr const char* gateRelease        = "gate_release";
inline constexpr const char* transEnable        = "trans_enable";
inline constexpr const char* transAttack        = "trans_attack";
inline constexpr const char* transSustain       = "trans_sustain";

// -------------------------------------------------------- Voxy De-Esser
inline constexpr const char* deessEnable        = "deess_enable";
inline constexpr const char* deessFreq          = "deess_freq";
inline constexpr const char* deessThreshold     = "deess_threshold";
inline constexpr const char* deessAmount        = "deess_amount";
inline constexpr const char* deessMode          = "deess_mode";
inline constexpr const char* deessListen        = "deess_listen";

// ------------------------------------------------------ Voxy Saturation
inline constexpr const char* satEnable          = "sat_enable";
inline constexpr const char* satType            = "sat_type";
inline constexpr const char* satDrive           = "sat_drive";
inline constexpr const char* satTone            = "sat_tone";
inline constexpr const char* satMix             = "sat_mix";
inline constexpr const char* satOutput          = "sat_output";

// ------------------------------------------------------------ Voxy Air
inline constexpr const char* airEnable          = "air_enable";
inline constexpr const char* airAmount          = "air_amount";
inline constexpr const char* airFrequency       = "air_frequency";
inline constexpr const char* airExciter         = "air_exciter";
inline constexpr const char* airPresence        = "air_presence";
inline constexpr const char* airBrightness      = "air_brightness";

// ---------------------------------------------------------- Voxy Space
inline constexpr const char* spaceEnable        = "space_enable";
inline constexpr const char* reverbEnable       = "reverb_enable";
inline constexpr const char* reverbType         = "reverb_type";
inline constexpr const char* reverbDecay        = "reverb_decay";
inline constexpr const char* reverbPredelay     = "reverb_predelay";
inline constexpr const char* reverbTone         = "reverb_tone";
inline constexpr const char* reverbMix          = "reverb_mix";
inline constexpr const char* delayEnable        = "delay_enable";
inline constexpr const char* delaySync          = "delay_sync";
inline constexpr const char* delayTime          = "delay_time";
inline constexpr const char* delayDivision      = "delay_division";
inline constexpr const char* delayFeedback      = "delay_feedback";
inline constexpr const char* delayFilter        = "delay_filter";
inline constexpr const char* delayPingPong      = "delay_pingpong";
inline constexpr const char* delayMix           = "delay_mix";
inline constexpr const char* duckAmount         = "duck_amount";
inline constexpr const char* duckRelease        = "duck_release";

// ------------------------------------------------------------- Voxy FX
inline constexpr const char* fxEnable           = "fx_enable";
inline constexpr const char* chorusEnable       = "chorus_enable";
inline constexpr const char* chorusRate         = "chorus_rate";
inline constexpr const char* chorusDepth        = "chorus_depth";
inline constexpr const char* chorusMix          = "chorus_mix";
inline constexpr const char* doublerEnable      = "doubler_enable";
inline constexpr const char* doublerWidth       = "doubler_width";
inline constexpr const char* doublerDetune      = "doubler_detune";
inline constexpr const char* doublerMix         = "doubler_mix";
inline constexpr const char* telephoneEnable    = "telephone_enable";
inline constexpr const char* telephoneAmount    = "telephone_amount";
inline constexpr const char* radioEnable        = "radio_enable";
inline constexpr const char* radioAmount        = "radio_amount";
inline constexpr const char* formantEnable      = "formant_enable";
inline constexpr const char* formantShift       = "formant_shift";

// ------------------------------------------------------- Voxy Analyzer
inline constexpr const char* analyzerEnable     = "analyzer_enable";
inline constexpr const char* analyzerSource     = "analyzer_source";
} // namespace vox::pid

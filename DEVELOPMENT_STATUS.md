# VOXYMY - Development status

**Current stage: DSP implementation in progress.** The initial foundation remains intact. The latest commits add the first real-time tone modules, but this is not a finished vocal processor and must not yet be distributed as a completed product.

## Implemented in source

| Module | Status | Current behaviour |
|---|---|---|
| Global input/output gain and bypass | Implemented | Smoothed gain and click-free bypass from Stage 0 |
| VOXY PREAMP | Initial DSP | Drive/character waveshaping and output trim |
| VOXY EQ | Initial DSP | High-pass, four parametric bell bands and low-pass |
| VOXY SATURATION | Initial DSP | Tape-like tanh / tube-like atan shaping, mix and output |
| VOXY AIR | Initial DSP | High-shelf air/presence/brightness stage |
| VOXY TUNE | Not implemented | Parameter surface only; no pitch detection or correction |
| VOXY HARMONY | Not implemented | Parameter surface only; no generated harmony voices |
| VOXY DYNAMICS | Not implemented | Compressor, gate and transient controls have no DSP yet |
| VOXY DE-ESSER | Not implemented | No sibilance detector or gain reduction yet |
| VOXY SPACE | Not implemented | No reverb/delay processing or tails yet |
| VOXY FX | Not implemented | Chorus/doubler/telephone/radio/formant controls have no DSP yet |
| VOXY ANALYZER | Not implemented | No FFT/spectrum display pipeline yet |

The four tone modules are real audio processing, but they are an initial implementation: parameter smoothing, advanced filter slopes, oversampling, complete module tests and listening validation are still required. They are not being represented as production-ready.

## Remaining engineering work

1. **VOXY TUNE:** monophonic vocal pitch detection, voiced/unvoiced confidence, scale/key quantisation, retune smoothing, humanize/vibrato preservation, formant-aware pitch shifting and selectable latency/quality modes.
2. **VOXY HARMONY:** two independent pitch-shifted voices, diatonic interval mapping against the selected key/scale, level/pan/formant controls, voice-leading and latency compensation.
3. **Dynamics / De-Esser:** real compressor with soft knee and mix, gate, transient shaping, split/wideband de-essing and listen mode.
4. **Space / FX:** predelay + algorithmic reverb, tempo-synced delay, feedback filtering, ducking, chorus, doubler, telephone/radio filters and formant processing.
5. **Analyzer:** lock-free audio-to-GUI spectrum/meter transfer with no allocations in the audio callback.
6. **Product completion:** smoothing and denormal protection for every stage, bypass latency compensation, factory/user preset manager, complete PDF manual, GUI bindings, automated DSP tests, pluginval, Windows MSVC build and FL Studio 25 validation.

## Verification status

- The Stage 0 Linux foundation previously passed 35 Catch2 cases and pluginval strictness 5.
- The new tone-module commits have **not yet been compiled or tested** in this environment.
- The Windows GitHub Actions workflow is present, but no run result or Windows artifact has been confirmed for these commits.
- No Windows VST3 bundle or installer EXE is currently verified.
- No claim is made that VOXYMY is ready for production or distribution.

## Important technical / licensing notes

- Real-time audio processing implementations must not allocate, lock, perform file/network I/O or call UI code.
- Any pitch-shifting implementation must be measured for latency, artefacts, CPU and stability at supported sample rates and block sizes.
- JUCE's licence terms must be checked before distributing closed-source binaries.

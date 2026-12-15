# VOXYMY - Development status

**Current state: all three previously missing module classes are now implemented and wired into the processing chain as first-pass DSP. This is not yet a production release.** The code has been committed, but the latest commits have not been compiled or validated in Windows/FL Studio.

## Module status

| Module | Source status | Remaining quality work |
|---|---|---|
| VOXY TUNE | Pitch tracking, key/scale note selection and delay-line pitch correction implemented | Improve pitch tracking, retune behaviour, formant preservation, vibrato/humanize controls, artefacts and measured latency |
| VOXY HARMONY | Two independently enabled pitch-shifted voices, interval selection, level and stereo pan implemented | Formant preservation, more robust voice-leading, improved pitch shifting and latency alignment |
| VOXY ANALYZER | FFT spectrum analysis with atomic band transfer and live 64-band GUI display | Input/output source selection, calibrated frequency scale, peak hold, metering and profiling |
| VOXY PREAMP / EQ / SATURATION / AIR | First-pass DSP integrated | Smoothing, oversampling, advanced filter slopes and listening validation |
| VOXY DYNAMICS / DE-ESSER | First-pass DSP integrated | Detector/link modes, split-band behaviour, smoothing and calibrated controls |
| VOXY SPACE / FX | First-pass DSP integrated | Predelay, feedback filtering, proper ducking, doubler and formant algorithms, tail/latency validation |

## New source files

- `Source/Modules/PitchModule.h/.cpp`: shared pitch tracker and pitch-shifting engine for Tune and Harmony.
- `Source/Modules/AnalyzerModule.h/.cpp`: FFT spectrum analysis with lock-free atomic band values.
- `Source/GUI/AnalyzerView.h/.cpp`: live spectrum visualization.
- `Tests/Test_PitchAndAnalyzer.cpp`: initial tests for finite output and analyzer activity.
- `Tests/Test_UtilityDsp.cpp`: initial regression tests for Dynamics, De-Esser, Space and FX.

The module factory now creates PitchModule for Tune/Harmony and AnalyzerModule for Analyzer. The editor displays the live analyzer. The processor reports an 8-second maximum effect tail.

## Important limitations

- Tune/Harmony use a lightweight autocorrelation detector and modulated delay-line pitch shifter. This is an initial real-time algorithm, **not** a formant-preserving studio-grade pitch-shifting engine. Artifacts, octave errors and latency must be measured and improved.
- Tune humanize, vibrato depth/rate and vocal-range selection are now wired into the initial DSP. Per-voice formant controls are still not implemented; formant-preserving pitch shifting remains a release blocker.
- Analyzer currently analyzes the post-chain signal. The Input/Output source parameter is not yet used to select a different tap.
- Some registered controls in other modules are still not fully implemented. See source before relying on any specific knob.
- The recent tests are not evidence of a passing build until the Windows workflow completes successfully.

## Verification status

- Stage 0 foundation previously passed 35 Catch2 cases and pluginval strictness 5, before the newer DSP code.
- The current Pitch, Analyzer and Utility DSP changes have **not yet been compiled or tested** in this environment.
- The previously observed Windows Actions run predates the latest Pitch/Analyzer commits; it does not validate the current HEAD.
- No current VST3 bundle or installer EXE has been verified.
- Do not use the current branch in irreplaceable sessions or distribute it as a finished product.

## Real-time and licensing requirements

Audio-thread code must not allocate, lock, perform I/O or call GUI code. DSP state buffers are allocated in prepare(). Parameter smoothing, denormal protection, CPU profiling and stability across sample rates/block sizes still require a full audit. Closed-source JUCE distribution requires a licence that permits the intended use; verify current JUCE terms before release.

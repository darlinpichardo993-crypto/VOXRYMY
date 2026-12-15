# VOXYMY - Development status

**Current state: DSP prototypes integrated; not release-ready.** Recent commits added working first-pass audio algorithms for Dynamics, De-Esser, Space and FX and connected them to the serial chain. The code has not yet been compiled or listened to in a DAW. A module marked as integrated is not automatically production quality.

## Module status

| Module | Source status | Known limitations |
|---|---|---|
| Global gain / bypass | Implemented foundation | Needs host/automation regression tests |
| VOXY PREAMP | Initial DSP | Character models are simple waveshaping; smoothing and oversampling remain |
| VOXY EQ | Initial DSP | Filter coefficients currently update per block; slope selector not yet implemented |
| VOXY SATURATION | Initial DSP | Basic tanh/atan curves; oversampling and alias control remain |
| VOXY AIR | Initial DSP | Basic high shelf; exciter control is not implemented |
| VOXY DYNAMICS | First-pass DSP integrated | Compressor, gate and transient shaping are simplified; no dedicated detector/link modes or full smoothing |
| VOXY DE-ESSER | First-pass DSP integrated | Basic high-frequency detector; split-band/wideband modes and listen calibration need work |
| VOXY SPACE | First-pass DSP integrated | Algorithmic reverb and delay; predelay, tone filtering, proper ducking and tail reporting need work |
| VOXY FX | First-pass DSP integrated | Chorus and telephone/radio coloration; doubler and formant shifting are not implemented |
| VOXY TUNE | Not implemented | No pitch detector, scale correction or pitch shifter |
| VOXY HARMONY | Not implemented | No generated harmony voices or formant-preserving pitch shifting |
| VOXY ANALYZER | Not implemented | No FFT spectrum UI or lock-free spectrum transfer |

## Critical remaining work

1. **VOXY TUNE:** robust monophonic pitch tracking (voicing confidence, octave error rejection, low/high register support), key/scale note mapping, retune glide, humanize and vibrato preservation, formant-preserving pitch shifting, quality/latency modes and measured latency.
2. **VOXY HARMONY:** two independent voices with diatonic note selection, voice-leading, pitch shifting, formant control, level/pan, latency alignment and stereo behavior.
3. **Finish Dynamics / De-Esser / Space / FX:** parameter smoothing, correct mode handling, predelay, tone filters, feedback filtering, true doubler/formant algorithms, denormal safety, stable tails and CPU profiling.
4. **Analyzer:** FFT windowing, lock-free audio-to-GUI data transfer, spectrum rendering and meter tests.
5. **Core quality:** fix EQ coefficient changes without state discontinuities; implement all advertised controls; add automated impulse, sine, sweep, silence, denormal, mono/stereo, sample-rate and variable-block tests.
6. **Product delivery:** factory/user presets, complete parameter-bound GUI, PDF manual, pluginval, MSVC build, Windows installer and validation in FL Studio 25.

## Verification

- Stage 0 previously passed 35 Catch2 cases and pluginval strictness 5, before the new DSP code was added.
- The new CoreTone and Utility DSP files have **not been compiled or tested** in this environment.
- No successful Windows GitHub Actions run or VST3/EXE artifact has been verified for the latest commits.
- No claim is made that VOXYMY is production-ready. Do not use it on irreplaceable sessions until it has passed the full test matrix.

## Real-time and licensing requirements

Audio-thread code must not allocate, lock, perform I/O or call GUI code. Delay/reverb memory is allocated only in prepare(). All parameter changes must be smoothed where they can create discontinuities. Closed-source JUCE distribution requires a licence that permits the intended use; verify JUCE's current terms before release.

# VOXYMY - Professional Vocal Processing Suite

**YMY Audio Engineering** - JUCE 8 / C++20 / CMake - Windows x64 VST3 (target host: FL Studio 25).

> **Development status: first-pass DSP integrated, not release-ready.** VOXY TUNE, VOXY HARMONY and VOXY ANALYZER now have source implementations and are connected to the chain. Their latest commits have not yet been compiled or validated in FL Studio. Read DEVELOPMENT_STATUS.md for limitations and verification status.

## DSP modules

- **VOXY TUNE:** monophonic autocorrelation pitch tracking, key/scale note selection and delay-line pitch correction.
- **VOXY HARMONY:** two pitch-shifted voices with interval, level and stereo pan controls.
- **VOXY ANALYZER:** FFT-based 64-band live spectrum display.
- **VOXY PREAMP:** drive/character waveshaping and output trim.
- **VOXY EQ:** high-pass, four parametric bands and low-pass.
- **VOXY SATURATION:** tanh/atan waveshaping with mix and output.
- **VOXY AIR:** high-shelf air/presence/brightness.
- **VOXY DYNAMICS:** simplified compressor, gate and transient shaping.
- **VOXY DE-ESSER:** basic high-frequency detection and gain reduction.
- **VOXY SPACE:** algorithmic reverb and tempo-aware delay.
- **VOXY FX:** chorus and telephone/radio coloration.

These are first-pass implementations, not a claim of studio-grade or production-ready performance. Tune/Harmony currently use a lightweight delay-line shifter and do not yet provide formant preservation. Some advertised controls remain incomplete. No current Windows build or installer is verified.

## Build on Windows

Prerequisites: Windows 10/11 x64, Visual Studio 2022 with Desktop development with C++, CMake 3.22+, and Git.

```powershell
git clone https://github.com/darlinpichardo993-crypto/VOXRYMY.git
cd VOXRYMY
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

JUCE 8.0.12 and Catch2 3.7.1 are fetched by CMake. Expected VST3 bundle: build\\VOXYMY_artefacts\\Release\\VST3\\VOXYMY.vst3.

## Install in FL Studio 25

Only after a successful build and validation, install the VST3 bundle under C:\\Program Files\\Common Files\\VST3\\VOXYMY.vst3, then use **Options > Manage plugins > Find installed plugins**.

GitHub Actions workflow: https://github.com/darlinpichardo993-crypto/VOXRYMY/actions. A workflow file is not proof of a successful build or artifact.

## Licensing

JUCE is dual-licensed. Closed-source binary distribution requires a JUCE licence that permits the intended use. Check current JUCE terms before release.


CI validation branch: Windows build and tests are being run against the current DSP implementation before merging.

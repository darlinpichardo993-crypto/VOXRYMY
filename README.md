# VOXYMY - Professional Vocal Processing Suite

**YMY Audio Engineering** - JUCE 8 / C++20 / CMake - Windows x64 VST3 (target host: FL Studio 25).

> **Development status: DSP prototypes integrated, not release-ready.** Preamp, EQ, Saturation, Air, Dynamics, De-Esser, Space and some FX processing have first-pass source implementations. VOXY TUNE, VOXY HARMONY and VOXY ANALYZER remain unimplemented. The recent DSP commits have not yet been compiled or validated in a DAW. Read DEVELOPMENT_STATUS.md for exact limitations.

## First-pass DSP source

- **VOXY PREAMP:** drive/character waveshaping and output trim.
- **VOXY EQ:** high-pass, four parametric bands and low-pass.
- **VOXY SATURATION:** tanh/atan waveshaping with mix and output.
- **VOXY AIR:** high-shelf air/presence/brightness.
- **VOXY DYNAMICS:** simplified compressor, gate and transient shaping.
- **VOXY DE-ESSER:** basic high-frequency detection and gain reduction.
- **VOXY SPACE:** algorithmic reverb and tempo-aware delay.
- **VOXY FX:** chorus and telephone/radio coloration.

These are first-pass algorithms, not final production-grade implementations. Some registered controls are not yet fully implemented. TUNE/HARMONY/ANALYZER are not yet functional. Do not treat this repository as a finished product.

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

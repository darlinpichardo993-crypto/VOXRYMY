# VOXYMY - Professional Vocal Processing Suite

**YMY Audio Engineering** - JUCE 8 / C++20 / CMake - Windows x64 VST3 (target host: FL Studio 25).

> **Development status: DSP implementation in progress.** The repository contains the Stage 0 plugin foundation and the first real tone-processing modules (Preamp, EQ, Saturation and Air). VOXY TUNE, VOXY HARMONY, Dynamics, De-Esser, Space, FX and Analyzer are not implemented yet. The latest DSP commits have not yet been built or verified on Windows. See DEVELOPMENT_STATUS.md before using or distributing any build.

## Implemented source modules

- **VOXY PREAMP:** drive/character waveshaping and output trim.
- **VOXY EQ:** high-pass, four parametric bell bands and low-pass.
- **VOXY SATURATION:** tape-like and tube-like waveshaping with mix/output.
- **VOXY AIR:** high-shelf air/presence/brightness.

These are initial DSP implementations, not final production-grade modules. They still need parameter smoothing, deeper DSP tests, profiling and listening validation.

## Build on Windows

Prerequisites: Windows 10/11 x64, Visual Studio 2022 with Desktop development with C++, CMake 3.22+, and Git.

```powershell
git clone https://github.com/darlinpichardo993-crypto/VOXRYMY.git
cd VOXRYMY
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

JUCE 8.0.12 and Catch2 3.7.1 are fetched by CMake. The expected VST3 bundle is build\\VOXYMY_artefacts\\Release\\VST3\\VOXYMY.vst3.

## Install in FL Studio 25

After a successful Windows build, install the VST3 bundle under C:\\Program Files\\Common Files\\VST3\\VOXYMY.vst3, then use **Options > Manage plugins > Find installed plugins**.

The GitHub Actions workflow .github/workflows/windows-build.yml is intended to build/test/package the Windows VST3 and Inno Setup installer. A workflow file being present does not mean a build or artifact has passed; check https://github.com/darlinpichardo993-crypto/VOXRYMY/actions.

## Licensing

VOXYMY source is proprietary. JUCE is dual-licensed; distributing closed-source binaries requires a JUCE licence that permits the intended distribution. Check the current JUCE terms before release.

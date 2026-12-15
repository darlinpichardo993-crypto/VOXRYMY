# VOXYMY - Professional Vocal Processing Suite

**YMY Audio Engineering** - JUCE 8 / C++20 / CMake - VST3, Windows x64 (main target: FL Studio 25)

> **Status: Stage 0 (foundation).** The plugin loads, passes `pluginval` (Linux builds), saves/recalls
> state and applies input gain, output gain and bypass. **None of the eleven DSP modules exists yet.**
> See [DEVELOPMENT_STATUS.md](DEVELOPMENT_STATUS.md) for exactly what is implemented, tested and unverified.

## Repository layout

| Path | Contents |
|---|---|
| `Source/Parameters` | Stable parameter IDs, layout (117 parameters in 12 groups), state serialisation |
| `Source/PluginProcessor` | `VoxymyProcessor` (audio engine) and the VST3 entry point |
| `Source/PluginEditor`, `Source/GUI` | Editor, look-and-feel, meters, logo mark |
| `Source/Modules` | Module interface, chain, factory (`UnimplementedModule` placeholders) |
| `Source/DSP`, `Source/Utilities` | Shared DSP building blocks, lock-free helpers |
| `Source/Presets` | Preset data-model constants (no preset manager yet) |
| `Tests` | Catch2 tests + audio test harness (signals, measurements, allocation guard) |
| `Installer` | Inno Setup script |
| `Resources/Branding` | Original logo/icon artwork and the script that generates it |
| `.github/workflows` | Windows (MSVC) and Linux CI |
| `docs` | Engineering decisions |

## Build on Windows (exact steps)

Prerequisites: Windows 10/11 x64, **Visual Studio 2022** with the "Desktop development with C++" workload,
**CMake 3.22+**, **Git**. For the installer also **Inno Setup 6.3+**.

```powershell
git clone <your-repository-url> VOXYMY
cd VOXYMY
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target VOXYMY_VST3 VoxymyTests --parallel
ctest --test-dir build -C Release --output-on-failure
```

The first configure downloads JUCE (tag `8.0.12`, pinned in `CMakeLists.txt`) and Catch2 (`v3.7.1`).
Result: `build\VOXYMY_artefacts\Release\VST3\VOXYMY.vst3` (a folder bundle).

### Install the VST3

*Installer (recommended)* - build it, then run it as administrator:

```powershell
New-Item -ItemType Directory -Force build\staging | Out-Null
Copy-Item -Recurse -Force build\VOXYMY_artefacts\Release\VST3\VOXYMY.vst3 build\staging\VOXYMY.vst3
& "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" /DAppVersion=0.0.1 "/DStagingDir=$PWD\build\staging" Installer\VOXYMY.iss
# -> build\installer\VOXYMY_Setup.exe  (installs to C:\Program Files\Common Files\VST3\VOXYMY.vst3)
```

*Direct copy after every build* (needs an **administrator** terminal):
`cmake -S . -B build -DVOXYMY_COPY_AFTER_BUILD=ON` - JUCE then copies the bundle to
`C:\Program Files\Common Files\VST3` itself.

In FL Studio 25: *Options > Manage plugins > Find installed plugins*.

## Build on Linux (used for development checks)

```bash
sudo apt install ninja-build libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev \
                 libfreetype-dev libfontconfig1-dev xvfb
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target VOXYMY_VST3 VoxymyTests
xvfb-run -a ctest --test-dir build --output-on-failure      # xvfb only needed for the GUI smoke test
```

Offline: `-DVOXYMY_JUCE_DIR=/path/to/JUCE` uses an existing checkout.

## Tests

`VoxymyTests` (Catch2) covers parameter layout and ID stability, state recall (including hostile input),
bit-exact pass-through at 44.1/48/88.2/96 kHz and many buffer sizes, gain/bypass smoothness, mono/stereo
layouts, latency reporting, automation robustness, heap-allocation-free `processBlock`, and a GUI smoke test.

Adding a parameter? Append its ID in `ParameterIDs.h`/`ParameterLayout.cpp`, then regenerate the golden list
with `VOXYMY_WRITE_GOLDEN=1 ./VoxymyTests "[parameters]"` and commit it. **Never rename or remove a released ID.**

## Create the GitHub repository

```bash
cd VOXYMY
git init -b main           # already done in the delivered archive
git add -A && git commit -m "Stage 0: VOXYMY foundation"
git remote add origin https://github.com/<your-account>/VOXYMY.git
git push -u origin main
```
The workflow `.github/workflows/build.yml` then builds, tests, validates and packages automatically.

## Licensing - read before distributing

VOXYMY's own code is proprietary (`LICENSE`). **JUCE is dual-licensed (AGPLv3 or commercial JUCE licence tiers).**
Distributing closed-source plugin binaries built with JUCE requires a JUCE licence that permits it;
check the current terms at juce.com. The VST3 SDK bundled in JUCE has its own licence terms.

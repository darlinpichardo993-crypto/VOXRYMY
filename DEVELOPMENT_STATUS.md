# VOXYMY - Development status

**Current stage: 0 - Foundation (verified on Linux; Windows build NOT yet verified).**
Last updated: 2026-12-15. Waiting for approval before Stage 1.

## 1. Implemented AND tested (Linux, GCC 13.3, Debug and Release)

| Area | What exists | Evidence |
|---|---|---|
| Parameters | 117 parameters, 12 groups, stable IDs, ranges, defaults, version hint 1 | `[parameters]` tests: unique/well-formed IDs, defaults legal, APVTS starts at defaults, value text non-empty, golden ID list |
| State | Versioned XML state, validation, defaults for missing IDs, unknown IDs ignored, newer-version tolerant, UI size persisted | `[state]` tests incl. hostile values (NaN/inf/out of range/garbage), round trip, save->load->save identical, restore during playback |
| Input / output gain | Smoothed (30 ms linear ramp), +/-24 dB | dB accuracy, monotonic ramp without steps, target reached |
| Bypass | 15 ms click-free crossfade, bit-exact when engaged, works via parameter and `processBlockBypassed` | `[audio]` bypass tests |
| Pass-through | Bit-exact at unity | 44.1/48/88.2/96 kHz x blocks of 1, 7-1024 mixed, 64, 480, 512, 4096 |
| Mono / stereo | mono->mono, stereo->stereo only | layout acceptance tests + mono processing test |
| Robustness | Oversized host blocks, re-prepare at other rates/sizes, random automation of every parameter | `[audio]`, `[automation]` tests |
| Real-time safety (allocation) | Zero heap allocations in `processBlock` / `processBlockBypassed`, incl. automation and bypass changes | `[realtime]` test counting global `operator new` |
| Latency framework | Chain sums module latency; processor publishes it atomically; message thread reports to host; 0 samples in all modes today | `[latency]`, `[modules]` tests (mock module with latency) |
| Module architecture | `ProcessorModule`, `ModuleChain`, factory, 11 module IDs in signal order | `[modules]` tests |
| Meters | Lock-free peak transfer to GUI | `[meters]` test |
| Editor | Opens, timer runs, resizes (aspect-locked), size persists | `[gui]` smoke test under Xvfb |
| Test harness | Signal generators, measurements, runner, allocation guard - all self-tested | `[harness]` tests |
| Plugin validity | `pluginval` strictness 5: **SUCCESS** (Linux VST3, Debug and Release builds) | see section 4 |

## 2. NOT implemented (placeholders only - they pass audio through untouched)

All eleven DSP modules: Voxy Tune (Stage 5), Harmony (6), Preamp/EQ/Saturation/Air (2), Dynamics/De-Esser (3),
Space/FX (4), Analyzer (7). Their parameters are registered and automatable but **have no effect yet**;
in particular `global_latency_mode` currently changes nothing audible and nothing about latency.
Also missing: factory/user presets and preset manager (data-model constants only), PDF manual (Stage 8).

## 3. Written but UNVERIFIED (could not be run in this environment)

- **MSVC / Windows build** of the plugin and tests. Code avoids compiler-specific constructs and builds
  warning-free with GCC at `-Wall -Wextra -Wpedantic -Wshadow -Wsign-conversion`, but MSVC has not compiled it.
- **`VOXYMY.vst3` for Windows and loading in FL Studio 25.** Only a Linux VST3 was built and validated.
- **Inno Setup script** `Installer/VOXYMY.iss` and `VOXYMY_Setup.exe` (Inno Setup is not available here).
- **GitHub Actions workflows** (YAML syntax checked; never executed). pluginval download URLs and the
  `choco install innosetup` step are untested on the runner.
- `pluginval` on Windows; AddressSanitizer/UBSan/ThreadSanitizer runs; CPU benchmarks; long soak tests.
- Real-time safety beyond allocation (locks/blocking) is by code review only - there is no automated lock detector.
- Visual quality of the editor on Windows (only rendered under Xvfb; not inspected by eye).

## 4. Verification report (actual results)

| Check | Result |
|---|---|
| Configure (CMake 3.28, Ninja, GCC 13.3), JUCE 8.0.12 + Catch2 3.7.1 via FetchContent | OK |
| Build `VOXYMY_VST3` + `VoxymyTests`, Debug | OK, 0 warnings in project sources |
| Build `VOXYMY_VST3` + `VoxymyTests`, Release | OK |
| Unit tests, Debug | **35 / 35 cases passed, 58,929 assertions** |
| Unit tests, Release (and via `ctest`) | **35 / 35 passed** |
| pluginval 1.x, strictness 5, in-process: Debug VST3 | SUCCESS |
| pluginval, strictness 5: Release VST3 | SUCCESS |
| Mutation check (deliberate heap allocation + wrong gain in the processor) | Tests failed as intended; code restored and re-verified |

Defects found and fixed during Stage 0: missing `C` language in CMake project (JUCE needs it), invalid bundle ID
(spaces), `JUCE_MODAL_LOOPS_PERMITTED` conflicting with the GUI test, and three bugs in my own tests
(loose gain bound, exact float comparisons, an allocation self-test the Release optimiser removed).

## 5. Known limitations / risks

- Bypass dry path is not latency-compensated (irrelevant at 0 latency; must be fixed with Stage 5).
- `getTailLengthSeconds()` returns 0 until Voxy Space exists.
- Per-sample `SmoothedValue` gain is scalar code; fine now, revisit if profiling asks.
- JUCE licence: you need a JUCE licence matching how you distribute (see README).
- Fixed-size VST3 parameter count (117) is well within host limits but every new module adds more.

## 6. Proposed Stage 1 (awaiting your approval)

DSP core: shared biquad/filter primitives, envelope followers, oversampling helper, parameter-to-DSP smoothing
helpers, dB/frequency utilities, latency-compensated bypass delay, and unit tests with frequency-response and
THD measurement tools in the harness - no audible module yet.

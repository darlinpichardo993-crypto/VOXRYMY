# Changelog

Format: [Keep a Changelog](https://keepachangelog.com), versions follow [SemVer](https://semver.org).

## [0.0.1] - 2026-12-15 - Stage 0: foundation

### Added
- CMake project (JUCE 8.0.12 pinned, Catch2 3.7.1 pinned), VST3 target, static MSVC runtime.
- `VoxymyProcessor`: mono/stereo, smoothed input/output gain, click-free bypass crossfade, peak meters,
  latency reporting framework, allocation-free audio path.
- 117 automatable parameters in 12 groups with stable IDs, ranges, defaults and version hints.
- Versioned state serialisation with validation/migration hook; editor size persisted.
- Module architecture (`ProcessorModule`, `ModuleChain`, factory) with explicit `UnimplementedModule` placeholders.
- Editor with VOXYMY navy/electric-blue identity: input/output knobs, bypass, level meters, module status panel.
- Original logo/icon/installer artwork + generator script.
- Catch2 suite (35 test cases) and audio test harness.
- GitHub Actions (Windows MSVC build/test/package/installer, Linux tests + pluginval), Inno Setup installer script.

### Not yet implemented
- All eleven DSP modules, presets, manual. See DEVELOPMENT_STATUS.md.

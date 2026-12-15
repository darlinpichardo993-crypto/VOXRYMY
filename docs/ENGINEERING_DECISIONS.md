# Engineering decisions (Stage 0)

| Decision | Rationale |
|---|---|
| JUCE 8.0.12, C++20, CMake `FetchContent` with a pinned tag | Reproducible builds with no vendored copy of JUCE. Bump deliberately via `VOXYMY_JUCE_TAG`. |
| VST3 only; static MSVC runtime | Requested target; no VC++ redistributable needed on the user's PC. |
| `VoxymyCore` is a CMake INTERFACE library | The test executable compiles the exact sources that ship in the plugin. |
| Parameter IDs `module_name`, version hint 1, golden-file test | IDs are the contract with saved projects and host automation; the test makes accidental renames fail CI. |
| All planned parameters exist from Stage 0 | Avoids re-writing the foundation and breaking projects as modules arrive. Parameters whose DSP is missing do nothing yet and are **not** shown in the editor. |
| Latency modes: Zero / Low / High Quality as a global choice parameter | Modules read the mode per block; a module that changes latency exposes it through `getLatencySamples()`; the processor publishes it via an atomic and a 10 Hz message-thread timer calls `setLatencySamples` (the audio thread never talks to the host). |
| Only mono->mono and stereo->stereo | Predictable behaviour in FL Studio; surround is out of scope. |
| Bypass = 15 ms crossfade, chain reset once fully bypassed | No clicks; no stale delay/reverb tails on re-engage. **Known limitation:** the dry path is not latency-compensated (matters once Tune/Harmony add latency; Stage 5 task). |
| Gains use a 30 ms linear ramp per sample | No zipper noise; unity gain is a bit-exact pass-through. |
| Hosts delivering more samples than announced are handled by chunking | No reallocation and no crash. |
| `UnimplementedModule` reports `isImplemented() == false`; the UI shows it | Nothing pretends to work. |
| State: validate every value, defaults for missing IDs, ignore unknown IDs, version property + migration hook | Old/new/corrupt projects load safely. |
| Real-time rules | No allocation, locks, I/O or `juce::Timer`/message calls on the audio thread. Verified by a test that counts global `operator new` calls during `processBlock`. |

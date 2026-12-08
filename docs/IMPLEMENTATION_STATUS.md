# HUNTERICE RECORDS - GBDV-1 — Implementation Status

## Current validated baseline

- Product/VST3 display name: Hunterice Records - GBDV-1.
- Active development branch: feature/fuzz-effect-stage.
- main remains untouched.
- JUCE is pinned to 8.0.6 through CMake FetchContent.
- Windows x64 VST3 build and DSP tests passed in Actions run #11: https://github.com/Hunterice349/GBDV---1/actions/runs/48092549227
- The user installed the #11 artifact and confirmed Overdrive and Fuzz both work in FL Studio and sound different from one another.
- Metadata-only commit #12 marked those two user-verified effects as tested. Actions run #12 passed: https://github.com/Hunterice349/GBDV---1/actions/runs/48098633012

## Functional effects

### Overdrive
- [x] Dedicated DSP module with no dependency on the editor.
- [x] Drive, Tone, Level, classic Dry/Wet MIX and effect bypass.
- [x] 20 ms parameter ramps to reduce zipper noise.
- [x] Mono/stereo processing, DC blocking and finite-value protection.
- [x] APVTS parameters with stable IDs and host automation support.
- [x] APVTS state serialization and restoration.
- [x] Functional rotary controls and effect enable switch in the editor.
- [x] Automated DSP tests.
- [x] Windows x64 Actions build.
- [x] User-confirmed FL Studio loading and audio operation.

### Fuzz
- [x] Independent DSP module.
- [x] Drive, Tone, Level, classic Dry/Wet MIX and effect bypass.
- [x] Parameter smoothing, mono/stereo processing, DC blocking and finite-value protection.
- [x] APVTS parameters with stable IDs and host automation support.
- [x] APVTS state serialization and restoration.
- [x] Functional rotary controls and effect enable switch in the editor.
- [x] Automated DSP tests.
- [x] Windows x64 Actions build.
- [x] User-confirmed FL Studio operation and distinct sound character.

## Catalogue and architecture

- [x] Static effect registry with permanent IDs, categories, tags and status.
- [x] Offline, case-insensitive catalogue search.
- [x] Multi-term, case-insensitive search with allocation-free matching.
- [x] Exact status filtering and availability checks.
- [x] Dedicated registry tests for ID uniqueness, lookup, multi-term search, status filtering and bounded result spans.
- [ ] FX Browser UI.
- [ ] Pedalboard editing UI and chain execution.
- [ ] Multi-effect parameter engine and routing.
- [ ] Versioned project state save/restore.
- [ ] Visual-only skin manager.

## Planned effect catalogue

Hard Clip, Cabinet Simulator, Chorus, Phaser, Delay, Reverb, Compressor, Stereo Width, Vocal Pitch, Vocal Formant, Vocoder and Noise Reduction remain planned metadata entries. They are not yet usable DSP effects.

## Compatibility and validation policy

- Preserve the VST3 manufacturer/plugin codes, product identity, mono/stereo bus contract and existing parameter IDs.
- Keep JUCE pinned until a deliberate upgrade is tested.
- Prefer additive changes and do not replace working processor/editor files for unrelated features.
- No new artifact is considered FL Studio-verified until the user installs and tests it in the host.
- A successful Actions build proves compilation and automated test execution, not full DAW audio/UI compatibility.

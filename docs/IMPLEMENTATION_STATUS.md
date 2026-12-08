# HUNTERICE RECORDS - GBDV-1 — Implementation Status

## Current validated baseline

- Product/VST3 display name: Hunterice Records - GBDV-1.
- Active development branch: feature/fuzz-effect-stage.
- main remains untouched.
- JUCE is pinned to 8.0.6 through CMake FetchContent.
- Windows x64 VST3 build and DSP tests passed for the previous validated Overdrive/Fuzz baseline.
- The user installed the previous artifact and confirmed Overdrive and Fuzz both work in FL Studio and sound different.

## Functional effects

### Overdrive
- [x] Dedicated DSP module with no dependency on the editor.
- [x] Drive, Tone, Level, classic Dry/Wet MIX and effect bypass.
- [x] Parameter smoothing, mono/stereo processing, DC blocking and finite-value protection.
- [x] APVTS parameters with stable IDs, automation and state serialization.
- [x] Functional editor controls, automated DSP tests and user-confirmed FL Studio operation.

### Fuzz
- [x] Independent DSP module.
- [x] Drive, Tone, Level, classic Dry/Wet MIX and effect bypass.
- [x] Parameter smoothing, mono/stereo processing and finite-value protection.
- [x] APVTS parameters with stable IDs, automation and state serialization.
- [x] Functional editor controls, automated DSP tests and user-confirmed FL Studio operation.

### Chorus
- [x] Independent modulated-delay DSP module with preallocated delay buffers.
- [x] Rate, Depth, MIX and bypass controls with parameter smoothing.
- [x] Mono/stereo processing, independent channel modulation and finite-value protection.
- [x] APVTS parameter IDs, host automation and plugin-state serialization.
- [x] Dedicated DSP tests for dry MIX, bypass, modulation, stereo behavior, silence and invalid values.
- [ ] Windows Actions validation for this change.
- [ ] User-confirmed FL Studio loading and listening test.

## FX catalogue and interface

- [x] Static effect registry with permanent IDs, categories, tags and status.
- [x] Offline multi-term search, status filtering and registry tests.
- [x] First three effect panels: Overdrive, Fuzz and Chorus.
- [x] Initial visual skin selector: Ironworks, Neon Ember, Aurora Motion and Cyber Pulse.
- [x] Animated neon accents are editor-only and do not enter the audio callback.
- [ ] Persist skin choice independently from audio parameters.
- [ ] FX Browser UI and searchable library.
- [ ] Pedalboard editing, drag/drop, reorder and a configurable 12-slot chain.
- [ ] Amp head, cabinet simulation, microphone models and IR loading.
- [ ] Delay, Reverb, Phaser, Compressor, EQ and remaining catalogue effects.
- [ ] Versioned project-state and routing graph.

## Planned effect catalogue

Hard Clip, Cabinet Simulator, Phaser, Delay, Reverb, Compressor, Stereo Width, Vocal Pitch, Vocal Formant, Vocoder and Noise Reduction remain planned metadata entries. They are not yet usable DSP effects.

## Compatibility and validation policy

- Preserve VST3 manufacturer/plugin codes, product identity, mono/stereo bus behavior and existing parameter IDs.
- Keep JUCE pinned until a deliberate upgrade is tested.
- Prefer additive changes and do not replace working DSP modules.
- CI success proves compilation and automated test execution, not FL Studio audio/UI compatibility.
- Do not claim a new effect is user-tested until the user installs and validates it in FL Studio.

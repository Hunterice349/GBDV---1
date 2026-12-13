# Pedal Emulation Implementation Plan

## Safety baseline

- Stable reference before this work: Windows VST3 workflow run #504 (commit `721d78a304bd33192041b2c2e433670f67183316`).
- Keep all work on `feature/pedal-emulation-visual-unification`; do not rewrite or force-push history.
- Preserve the existing JUCE/APVTS parameter IDs and legacy project-state migration.
- Keep the existing single-instance routing behavior until slot-owned DSP instances and slot-owned parameter state are implemented and tested.
- Never claim FL Studio compatibility from CI alone. CI is a build/automated-validation gate; manual FL Studio loading and audio checks remain separate.

## Findings confirmed in the current processor

1. The runtime has 13 effect indices (0..12), while the archive catalogue describes 32 pedal models. They are not equivalent inventories.
2. The audio callback currently routes each active chain position through one shared DSP object per effect index.
3. `setEffectInChain()` rejects adding an effect index already present in the chain.
4. `applyPedalChainLayout()` validates the legacy unique-effect layout before publishing it.
5. The chain state has ten positions and per-position MIX / enabled masks, but this alone does not provide independent DSP or parameter state.
6. The current generic tile controls are not individual pedal faces. Fuzz and Overdrive have dedicated artwork/control paths; most other models do not.
7. Chorus, Phaser, Ring Modulator, Flanger, Tremolo, Vibrato and Delay are currently represented as separate runtime indices. A single user-facing Modulation pedal requires a mode parameter and a deliberate routing/parameter migration; it must not silently discard old project state.

## Required architecture before enabling duplicate pedals

- Each of the ten chain slots owns an independent DSP instance (or an explicitly cloneable processor state) for its selected model.
- Each slot owns independent parameter values, smoothing state, bypass state and MIX.
- State serialization stores model ID plus per-slot parameter state; old project states migrate deterministically.
- UI selection, library insertion, footswitches, reorder, duplicate removal and automation address a slot identity, not only a global effect type.
- Audio processing performs no allocations or locks in the audio callback.
- Duplicate-chain tests must exercise the actual processor routing, not only the order encoder.

## Visual model requirements

- One model metadata source drives both the library chooser and pedalboard: stable model ID, display name, manufacturer, artwork key, control labels/ranges, LED and footswitch geometry.
- Each face image is cropped/trimmed and optimized once; knobs, LED and footswitch are separate interactive overlays with hitboxes aligned to the artwork.
- Artwork is not a substitute for DSP. A model is marked ready only when its controls are mapped to functioning parameters and its DSP behavior is implemented.
- The pink multi-effect pedal is one `Modulation` model with selectable modes. Moog MF-102 Ring Modulator and Boss SL-2 Slicer remain separate models.
- The library may contain more entries than the active pedal catalogue; unavailable models must be labelled as not yet implemented and cannot be inserted.

## Acceptance gates for each implementation step

1. Windows VST3 build succeeds.
2. Existing DSP and state-safety tests pass.
3. New tests cover the changed behavior, including state save/restore and mono/stereo where relevant.
4. pluginval and packaging checks pass.
5. Packaged VST3 stays below 10 MB; 5 MB is the preferred target.
6. Manual FL Studio validation is recorded separately (load, save/reopen project, audio, automation, bypass, duplicate instances).

## First implementation sequence

1. Add processor-level slot identity and independent per-slot DSP/parameter storage without changing legacy model IDs.
2. Add real processor tests for two identical pedals in separate slots, independent controls/MIX/bypass, reordering and project restore.
3. Only after those pass, enable duplicate insertion in the library and pedalboard.
4. Build the shared model metadata/artwork renderer and unify library and board visuals.
5. Consolidate modulation modes and migrate legacy modulation entries without breaking existing sessions.
6. Implement remaining archive pedal models family by family, keeping the catalogue honest about readiness.

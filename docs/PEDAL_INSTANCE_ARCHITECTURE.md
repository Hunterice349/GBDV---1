# Pedal Instance Architecture — Safe Migration Design

Branch: `feature/pedal-emulation-visual-unification`
Repository: `Hunterice349/GBDV---1`
Status: design derived from the current processor implementation; no audio routing changes in this document commit.

## 1. Verified current constraints

The current processor has ten physical chain slots, but its persisted chain identity is still a ten-nibble array of integer effect-type indices (0–12). The processor's authoritative occupancy state is a 13-bit `activeEffectMask`, so occupancy is per effect type, not per physical slot.

The source currently:
- compacts the chain using `compactPedalChain(order, activeEffectMask, ...)`;
- rejects duplicate identities through `isValidPedalOrderCode()`;
- stores one DSP object for Overdrive, Chorus, Hard Clip, Cabinet, EQ, Compressor and each PedalMod mode;
- has ten Fuzz DSP objects, but its parameter values are still shared through one set of APVTS Fuzz parameters;
- routes the audio by switching on the integer effect index;
- serializes the legacy order/mask plus global APVTS parameters.

The state-safety header already contains duplicate-aware helpers (`compactPedalChainBySlots`, `encodePedalOrder`, `isValidPedalOrderCodeAllowDuplicates`, `removePedalAtSlot`) and tests for them. These helpers are not yet the processor's active persistence/routing model. Their presence does not mean duplicate pedals are operational.

## 2. Target runtime model

Each occupied slot must own an independent pedal instance. A slot record must contain:
- stable device ID (for example `pedal.ibanez.ts9`, not a display name or array index);
- schema/version for that device's parameters;
- enabled/bypass state;
- slot MIX;
- serialized parameter values for that instance;
- a runtime DSP instance/state created outside the audio callback.

The device catalogue descriptor is immutable metadata: stable ID, manufacturer, exact model/revision, category, control schema, evidence status, DSP implementation status and artwork key. Catalogue metadata must not itself be used as the mutable runtime instance.

## 3. Audio-thread constraints

- Allocate DSP instances, buffers, convolution resources and parameter smoothing objects in preparation/control code, never in `processBlock`.
- Never take UI/state locks, parse XML, load images, or allocate memory in the audio callback.
- Publish chain changes as a fully prepared immutable snapshot; audio thread switches snapshots at a block boundary using a bounded lock-free handoff.
- Keep all per-instance parameter reads lock-free/atomic or use a correctly synchronized immutable parameter snapshot.
- Validate all parameter values for finiteness and clamp them to device-specific safe ranges.
- Keep latency and tail reporting consistent with the active chain; report conservative maximum tail where exact dynamic reporting is not practical.

## 4. State migration rules

1. Preserve every existing APVTS parameter ID. Do not rename or delete legacy parameters in the migration release.
2. Read legacy `effectOrderCode` and `activeEffectMask` exactly as the old processor did.
3. Convert each active legacy effect into one instance in the corresponding slot, preserving its old parameter values, enabled state and effective MIX.
4. Write a versioned per-slot instance tree in the new state format. Unknown properties must be retained when round-tripping where JUCE ValueTree permits it.
5. If a state has no new-format version, migrate it once; if it already has the new format, never re-run legacy migration over it.
6. If a state is malformed or contains an unknown device ID, skip only the invalid instance and preserve the rest of the project state.
7. Keep global user preferences (skin/scale) separate from project-specific pedal-chain state.

## 5. Safe implementation phases

### Phase A — model and tests
- Add stable IDs and a versioned slot-state representation in a standalone header.
- Add tests for empty/full chains, duplicate devices, ten distinct devices, reorder, remove exact slot, per-slot bypass/MIX, malformed IDs and state round trips.
- No changes to the current audio path.

### Phase B — compatibility bridge
- Add a legacy adapter that maps the 13 old effect identities into the new device IDs.
- Keep the existing processor path active; test old session restoration against captured fixtures.
- Do not change the default active mask or legacy parameter defaults until migration tests cover old and new sessions.

### Phase C — per-instance engine
- Introduce a prepared runtime instance per occupied slot and an immutable chain snapshot.
- Port one existing known-good effect first as a vertical slice: state -> instance parameters -> DSP -> bypass/MIX -> restore.
- Compare output against the legacy engine and require finite-output/stress tests.
- Expand only after this vertical slice passes CI and host validation.

### Phase D — archive device implementations
- Add each archive model under its own stable ID and device-specific parameter schema.
- For analogue circuits, use verified circuit revisions/component values and component-informed nonlinear models.
- For proprietary digital devices, implement documented/empirically measured behavior and label any approximation accurately; do not claim firmware identity without evidence.
- Add level-matched reference tests and record the measured tolerances.

### Phase E — catalogue and UI cutover
- Only expose an archive device as addable when its DSP implementation and parameter mapping are present.
- Bind artwork by stable device ID, never by fragile folder order or integer effect index.
- Preserve the existing visual pedalboard and cable layer while replacing its data source.
- Remove old catalogue entries only after the legacy migration and rollback path are validated.

## 6. Required release gates

A model is not marked fully emulated until:
- model/revision and source evidence are recorded;
- all controls have verified parameter mapping and expected direction/range;
- mono and stereo behavior, sample-rate changes, block-size changes and reset behavior pass;
- latency, tails, bypass and MIX are validated;
- no NaN/Inf, runaway feedback, denormal storm, buffer overrun or audio-thread allocation occurs;
- level-matched A/B tests against the reference hardware/captures meet the documented tolerance;
- Windows VST3 CI, macOS/Linux builds, automated tests and pluginval pass;
- the plugin opens, restores and runs in FL Studio without corrupting sessions.

A green CI run validates the code/build state for that commit only. It does not establish hardware fidelity or interactive DAW behavior.

# GBDV full-platform upgrade — audited baseline and acceptance gates

## Non-negotiable safety rules

- All work for this programme stays on `feature/gbdv-full-platform-upgrade`.
- The current base branch `feature/12-slot-duplicate-pedal-engine` is preserved. No force-pushes, resets, or direct edits to the default/stable branch.
- Every implementation stage must compile and pass its focused tests before the next stage is started.
- Preserve existing APVTS parameter IDs and migrate old project state; never silently discard an existing session.
- No allocation, file access, model inference, network request, blocking lock, or UI work in the audio callback.
- If the AI runtime is missing, the plug-in must still load, restore projects, and process audio normally.
- A feature is not "implemented" merely because its skin or library card exists. It must have functioning DSP, mapped controls, state persistence, and tests.
- CI is not proof of compatibility with every DAW. Validate the VST3 on Windows, Linux, and macOS, AU on macOS, then maintain a host smoke-test matrix.

## Size target

- Target: 5–7 MiB for the actual plug-in binary.
- Hard ceiling: 10 MiB for the actual plug-in binary, measured on the packaged release artefact.
- Report separately: VST3 binary/bundle, installer/package, artwork, optional AI runtime, and model weights.
- Do not reduce oversampling quality, filter order, precision, or model fidelity solely to hit the size target.
- Keep large AI models, reference media, and optional runtime resources outside the VST3 binary. Use compact metadata and vector/optimized artwork in the plug-in.

## Completed safe foundation: external photo artwork

- The 154 optimized artist/photo skins are no longer compiled into the VST3 binary. The compact JSON catalogue and essential Drive/Fuzz pedal-face assets remain embedded.
- The photo library is loaded lazily from the user's application-data directory: `Hunterice Audio/Skins/legacy` and `Hunterice Audio/Skins/inbox`. Missing or invalid image files are rejected by the existing bounded image loader; DSP and project state do not depend on artwork.
- Windows release packaging validates the 40 legacy and 114 catalogue images and includes them separately from the VST3 bundle. Cross-platform CI publishes the optimized skin folder alongside VST3/AU build artifacts.
- This is a packaging/UI-resource change only. It does not change audio processing, APVTS IDs, project serialization, latency, or preset format.
- Acceptance gate: build all targets, run all DSP/state tests, verify the external skin folder layout, and measure the actual Windows VST3 bundle. The binary size reduction is not considered proven until the new Windows artifact reports it.

## Archive inventory

The supplied `Pedal Skins.rar` was opened and its 32 pedal directories plus the patch-cable reference were inventoried. The archive also contains a prompt/instruction text file. The descriptions are research notes, not proof that every claimed circuit detail or schematic is verified. Each model needs a source-confidence record before claiming component-level accuracy.

| Archive folder | Identified model / family | Initial DSP family | Notes |
|---|---|---|---|
| ADSR | Pigtronix Attack Sustain / envelope attack-decay concept | Envelope, dynamics, transient shaping | Polyphonic envelope follower and retrigger behaviour; distinguish from a simple ADSR synth. |
| AMP | NUX Amp Academy NGS-6 | Amp preamp, power amp, cabinet/IR | Multi-model amp system; do not copy proprietary IRs or claim exact white-box equivalence without evidence. |
| Amp Bass | Tech 21 SansAmp Bass Driver DI | Bass preamp, tone stack, speaker voicing | Preserve Blend and bass-specific EQ/shift controls. |
| Autotune | MOOER Autuner (MVP1 family) | Pitch correction, delay/reverb support | Latency and monophonic/polyphonic behaviour need explicit design. |
| Chorus Flanger Phaser Tremolo Vibra Phase Liquid Auto Wah Stutt Ring Low Bit | AiTone AT-03 multi-modulation | Multi-mode modulation | One pedal with the archive's listed modes; confirm exact mode names against its text reference. |
| Compressor | Warm Audio Pedal76 / 1176-style compressor | FET compression | Nonlinear attack/release and ratio/knee behaviour matter. |
| Delay | BOSS DD-8 | Digital delay | Multiple delay algorithms; model-specific modulation/looper modes. |
| Delay 2 | BOSS DD-200 | Multi-mode digital delay | Separate model from DD-8; expanded modes and tempo behaviour. |
| Distortion | AFOT distortion (exact variant requires confirmation) | Distortion / clipping stages | Archive notes say official documentation is sparse; keep source confidence marked low until verified. |
| Drive | Empress Effects Drive | Multi-stage overdrive | Preserve the actual control count and available modes from the reference. |
| Drive 2 | Ibanez TS9 Tube Screamer | Op-amp/diode overdrive, tone network | Classic mid-hump topology; verify component values/revision. |
| Drive 3 | Wampler Tumnus | Klon-style overdrive/boost | Distinct from TS9 and Empress; preserve clean blend/boost topology where documented. |
| EQ | MXR Six Band EQ M109S | Graphic EQ | Six bands plus level; match frequency centres and gain range. |
| Exsp 1 | Electro-Harmonix Freeze Sound Retainer | Spectral/granular sustain capture | Needs bounded capture/hold design and deterministic tail handling. |
| Filter | Moog MF-101 Lowpass Filter | Resonant low-pass filter | Envelope amount and drive/filter interaction are important. |
| Fuzz | Dunlop FFM3 Jimi Hendrix Fuzz Face Mini (turquoise reference) | Germanium/silicon transistor fuzz family | Preserve correct FFM3 identity; don't conflate with FFM1/FFM2. |
| Fuzz 2 | Electro-Harmonix Soul Food | Klon-style transparent overdrive | Archive folder says Fuzz, but identified circuit family is overdrive; catalogue must classify by sound/circuit, not folder name. |
| Fuzz 3 | Electro-Harmonix Nano Big Muff Pi | Multi-stage sustain/fuzz | Distinct Big Muff topology and tone stack. |
| Harmonaiser | MOOER Harmonier MVP2 | Pitch-shift harmonizer | Requires interval/scale tracking and voice mix; distinguish from Autuner. |
| Looper | MOOER Loopation MVP3 | Looper / rhythm support | Requires safe audio capture/playback outside allocation on audio callback. |
| Octo Fuzz | MXR BFGO7 Octavio Fuzz | Octave-up fuzz | Rectification/octave generation and fuzz stages are core. |
| Pitcher | Electro-Harmonix Pitch Fork+ | Polyphonic pitch shifting | Multi-voice pitch-shift architecture; CPU/latency budget must be measured. |
| Reverb | BOSS RV-6 | Multi-algorithm reverb | Separate from RV-500 and BigSky MX. |
| Reverb 2 | BOSS RV-500 | Studio-grade multi-algorithm reverb | High-quality algorithmic reverb, presets and modulation. |
| Reverb 3 | Strymon BigSky MX | Premium multi-engine reverb | Large feature set; staged algorithm implementation and honest readiness labels. |
| Ring Modulator | Moog MF-102 Ring Modulator | Carrier oscillator, ring mod, LFO | Separate pedal from AT-03 modulation modes. |
| Synth FX | BOSS SY-1 | Guitar synthesizer | Multiple synth voices; pitch/envelope tracking and latency are critical. |
| Tremolo | BOSS SL-2 Slicer | Rhythmic amplitude/pattern modulation | Not merely a sine-wave tremolo; pattern sequencing is required. |
| Tuner | BOSS TU-3 | Pitch detection / tuner UI | No audible effect in normal tuning mode; keep outside audio effect routing if appropriate. |
| Vocoder 1 | BOSS VO-1 | Vocoder / envelope filter voice | Needs modulator/carrier architecture; mono/stereo and sidechain policy. |
| Vocoder 2 | Moog MF-107 FreqBox | Pitch tracking, VCO, FM and sync | Not a conventional vocoder; treat as oscillator/synth pedal. |
| Wah-Wah | Dunlop Cry Baby GCB-95 | Inductor-style resonant wah filter | Host automation should control treadle position; include optional auto-wah only as a separate mode. |

The archive's `Провода` folder is a patch-cable skin/reference, not an audio effect.

## Existing-code audit: confirmed architectural gaps

1. CMake currently declares VST3 on all platforms and AU on macOS. AAX is not configured. Do not promise AAX or every DAW without a separate SDK/host validation programme.
2. The processor's current audio routing has ten physical chain slots and 13 effect indices. The separate `PedalChainModel` and `PedalInstanceState` headers define up to 12 pedal instances, but the inspected processor path still uses the legacy ten-slot/effect-index representation.
3. In the inspected `processBlock`, Fuzz uses per-slot DSP objects; Overdrive, Chorus, HardClip, Cabinet, EQ, Compressor and the six PedalMod DSP engines are shared objects. Duplicate slots of those models therefore do not yet have fully independent DSP memory/state.
4. The inspected processor state saves the legacy effect order, active mask, slot-enabled mask, UI data and APVTS tree. It does not yet serialize the full `PedalInstanceState::ProjectState` per-slot model IDs and parameter values.
5. The inspected AI Studio component is a UI foundation. A separate draft branch contains a local WAV-analysis bridge, but its analyzer is deterministic/rule-based rather than a trained generative AI model. That branch must be reviewed and integrated only after its CI and runtime behaviour are verified.
6. Existing artwork catalogues and embedded skin assets are not a substitute for the 32 archive models' DSP. Keep catalogue status explicit: planned, in development, implemented, tested.

## Implementation order

### Stage 0 — baseline and inventory
- Preserve this branch point and record CI status/artifact sizes.
- Convert all archive text notes into structured per-model reference metadata, including source links, confidence, schematic availability, controls, ranges, and DSP family.
- Inspect every model note and image. Verify questionable claims and identify missing schematics before coding.
- Add a machine-readable pedal manifest as the single source for the library and pedal UI.

### Stage 1 — real pedal-instance engine
- Make the processor own independent per-instance DSP state and independent parameter values for every chain slot.
- Use stable instance IDs and model IDs; duplicates of the same model must be legal.
- Keep audio-thread work allocation-free and lock-free. Prepare all memory in prepareToPlay.
- Add processor-level tests for duplicate same-model pedals, independent controls, mix, bypass, reorder, mono/stereo, save/restore, malformed state, and sample-rate changes.
- Migrate old APVTS projects deterministically; preserve old parameter IDs and automation where possible.

### Stage 2 — DSP implementations
- Prioritize verified circuit models first: Fuzz variants, Drive variants, Distortion, Octavio, TS9/Tumnus/Empress, then modulation, filters, delay/reverb, dynamics, amp/cab and pitch/synth/looper families.
- Build each pedal from a documented topology/algorithm and verified controls. Distinguish circuit-derived models from perceptual approximations.
- Include anti-aliasing/oversampling where nonlinear processing needs it, parameter smoothing, DC management, finite-value protection, headroom and latency reporting.
- No shared mutable DSP state between duplicate pedal instances.

### Stage 3 — intuitive interface
- One catalogue/metadata source drives library cards, pedal face, knob labels, ranges, tooltips, LED state and automation names.
- Show only controls relevant to the selected pedal; label global slot MIX separately from pedal controls.
- Add search/category filters, clear insert/remove/reorder actions, per-pedal footswitches, readable values and sensible defaults.
- Preserve a clear signal-flow view and make active/bypassed states visually obvious.
- Avoid loading all large artwork at once; decode/cache outside the audio thread.

### Stage 4 — AI Studio
- Versioned local IPC contract and optional runtime manager.
- WAV analysis, reference retrieval, pedal/chain recommendations, prompt-based pedal design and image-to-control extraction with explicit user approval before changing a project.
- Model downloads and inference remain outside the plug-in bundle; offer optional model profiles and clear RAM/CPU requirements.
- AI output must pass schema validation, DSP/model allowlists and safety limits before it can modify a project.
- AI unavailable must never disable audio processing.

### Stage 5 — cross-platform and host validation
- CI: Windows VST3, Linux VST3, macOS VST3 and AU.
- Automated: DSP unit/stress tests, state migration, pluginval, binary size, dependency audit, packaging and malware scan.
- Host smoke tests: FL Studio (Windows), REAPER (Windows/macOS/Linux), Ableton Live (Windows/macOS), Logic Pro (macOS AU), Cubase (Windows/macOS), Studio One (Windows/macOS), Bitwig (Windows/macOS/Linux), Ardour (Linux/macOS). Only mark a host verified after an actual load, playback, automation, save/reopen and bypass test.
- Report unsupported formats and untested hosts honestly.

## Release gates

A stage may be merged only if:
1. Windows VST3 builds and all DSP/state tests pass.
2. Linux VST3 and macOS VST3/AU builds pass.
3. pluginval passes on each supported platform/format where available.
4. The actual VST3 binary is measured at or below 10 MiB (target 5–7 MiB); package size is reported separately.
5. Host smoke tests are recorded separately from CI.
6. No regressions in loading, audio, automation, preset/project restore, mono/stereo, latency, CPU, or bypass.
7. The change is reviewed as a small, reversible stage; production branches remain untouched until acceptance.

# HUNTERICE RECORDS - GBDV-1 — Architecture

## Product boundary

The current product is an audio FX processor only. Virtual instruments, synthesizers, drum machines, samplers, MIDI generators/sequencers and DAW functionality are out of scope for this development phase.

The host plugin remains the stable VST3 entry point. New functionality is added behind existing JUCE processor/editor interfaces. The VST3 manufacturer/plugin codes and existing mono/stereo bus contract are compatibility-sensitive.

## Layered design

- Plugin Adapter — JUCE AudioProcessor, host buses, automation and state callbacks.
- Audio Core — prepares and runs the active processing graph.
- Effect Registry — stable IDs and searchable metadata; it does not own DSP state.
- DSP Modules — independent processors with explicit prepare/process/reset contracts.
- Chain Router — ordered serial graph first; parallel/split/merge only with tested routing and latency compensation.
- Parameter Engine — stable parameter IDs, normalized ranges, smoothing and host automation.
- State Manager — versioned serialization of chain topology, effect IDs, parameters, bypass and MIX.
- FX Browser — offline search/filter/favorites/recently-used views over registry metadata.
- Pedalboard Manager — add, remove, reorder, duplicate and replace effects.
- Skin Manager — visual-only resources; a skin must never alter DSP or parameter values.
- Resource Manager — optional IRs and additional packs, loaded outside the audio callback.

## Real-time audio rules

The audio callback must not allocate or free memory, acquire blocking locks, access the filesystem, perform network operations, decode images, or load effect packs. All buffers and DSP state are prepared before processing. Parameter changes use real-time-safe communication and smoothing where needed.

Every DSP module must document channel support, latency, tail behavior, sample-rate behavior, CPU cost and parameter ranges. Output must remain finite. Mono and stereo layouts must be tested. Any module that changes latency must report it to the host so the chain can compensate where possible.

## Catalogue and identity

Every effect has a permanent, globally unique ID. Display names, tags and skins may change; IDs must not. An effect entry is not implemented merely because it appears in the browser. Status values are planned, inDevelopment, implemented and tested.

The tested status requires automated validation and documented listening/host checks appropriate to the module. Variants must represent meaningful parameter or behavior differences; renamed duplicates are not new effects.

The registry is metadata-only: it does not instantiate DSP modules, own parameter state or modify the audio path. Search is deterministic, case-insensitive and allocation-free. A multi-term query requires every term to match at least one field on the same effect entry.

## Product limits and extensibility

The target is up to 12 simultaneously active FX modules. The engine must reject or clearly report unsupported graph sizes rather than silently dropping modules.

The approximately 2 MB target applies to the compact core/plugin binary as an optimization goal, not as a guarantee for every toolchain or the complete installation. Optional cabinet/room impulse responses, extended skins and any future heavyweight voice models are separate resources. The core must remain useful offline without optional packs.

## Compatibility and change policy

- Keep JUCE pinned until a deliberate upgrade is tested.
- Preserve the VST3 manufacturer/plugin codes and existing mono/stereo bus behavior.
- Keep changes additive wherever possible.
- Do not replace working processor/editor files wholesale for unrelated features.
- The active development branch for the current validated baseline is feature/fuzz-effect-stage; main remains untouched.
- A feature is complete only after the Windows x64 Actions build and automated tests succeed. FL Studio compatibility is claimed only after an actual host test.

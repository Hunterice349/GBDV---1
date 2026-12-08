# HUNTERICE RECORDS - GBDV-1 — Architecture

## Product boundary

The product is an audio FX processor. Virtual instruments, synthesizers, drum machines, samplers, MIDI generators/sequencers and DAW functionality are out of scope.

The JUCE VST3 adapter, manufacturer/plugin codes and mono/stereo bus contract remain compatibility-sensitive.

## Layered design

- Plugin Adapter — JUCE AudioProcessor, host buses, automation and state callbacks.
- Audio Core — prepares and runs the active processing graph.
- Effect Registry — permanent IDs and searchable metadata; it does not own DSP state.
- DSP Modules — independent processors with explicit prepare/process/reset contracts.
- Chain Router — ordered serial graph first; parallel routing only with tested routing and latency compensation.
- Parameter Engine — stable parameter IDs, normalized ranges, smoothing and host automation.
- State Manager — versioned serialization of effect IDs, parameters, bypass and MIX.
- FX Browser / Pedalboard — effect discovery and editing; target up to 12 active modules.
- Skin Manager — visual-only resources, colors and animation. A skin must never alter DSP or audio parameters.
- Resource Manager — optional IRs and additional packs, loaded outside the audio callback.

## Real-time audio rules

The audio callback must not allocate or free memory, acquire blocking locks, access the filesystem, perform network operations, decode images or load effect packs. Delay buffers and DSP state are prepared before processing. Parameter changes use real-time-safe communication and smoothing.

Every DSP module must document channel support, latency, tail behavior, sample-rate behavior, CPU cost and parameter ranges. Output must remain finite. Mono and stereo layouts must be tested.

## Current signal path

The validated current serial order is Overdrive > Fuzz > Chorus. Chorus owns its delay memory, uses interpolated reads and independent left/right modulation. New modules must be integrated deliberately; metadata alone never makes an effect functional.

## Compatibility and change policy

- Keep JUCE pinned to 8.0.6 until a deliberate upgrade is tested.
- Preserve VST3 manufacturer/plugin codes and existing parameter IDs.
- Keep changes additive wherever possible.
- Keep visual animation on the message/UI thread; never run it in the audio callback.
- The active development branch is feature/fuzz-effect-stage; main remains untouched.
- A feature is complete only after Windows x64 Actions build and automated tests succeed. FL Studio compatibility is claimed only after an actual host test.

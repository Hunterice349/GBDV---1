# GBDV-1 Project Continuity and Recovery Baseline

Last verified source baseline: `feature/gbdv-control-deck-rebuild-safe` at commit `a5eeef184e47416b6b11c26d1191b7ecd029719d` (2026-12-10).

Recovery work branch: `feature/gbdv-foundation-recovery`, created from that exact baseline. Do not modify `main`, the archived VST3 package, or the source baseline branch directly.

## Release priority

1. Windows x64 VST3 must load, open, close, resize, save/restore state, and pass audio in FL Studio.
2. Preserve plugin identity, JUCE/CMake configuration, APVTS parameter IDs, mono/stereo buses, state compatibility, signal routing, bypass, and all existing DSP.
3. Keep the existing multi-effect foundation. Do not replace it with a Drive-only prototype.
4. Only then add missing DSP modules and extend the UI/library.
5. Keep changes isolated, validate every stage in GitHub Actions, and do not call CI success an FL Studio test.

## Verified baseline inventory

- 20 catalogue entries across 9 categories.
- 12 real DSP effect indices are integrated into the signal chain:
  - Overdrive, Fuzz, Hard Clip
  - Amp & Dual Cabinet
  - Chorus, Phaser, Ring Modulator, Flanger, Tremolo, Vibrato, Delay
  - Parametric EQ
- Registry status is explicit: 2 are marked user-tested (Overdrive, Fuzz), 10 are marked implemented but not user-tested, and 8 are planned (Reverb, Compressor, Stereo Width, Vocal Pitch, Vocal Formant, Vocoder, Noise Reduction, Limiter).
- 10 chain slots and 10 physical slot footswitches.
- Current editor has 6 parameter encoders plus 2 navigation encoders (library and chain). The long-term product design calls for 10 universal parameter knobs; this is not yet the current implementation.
- Current project includes 40 embedded factory skin images in `assets/skins/inbox`, a Skin Gallery component, image validation, lazy preview decoding, and persistent UI skin/scale settings.
- Current workspaces: Pedalboard and Modular Rack.
- Current DSP stress tests cover the integrated modules across 8 kHz, 44.1 kHz, 96 kHz, and 192 kHz, including non-finite and extreme inputs.
- APVTS and custom UI/chain state restoration are implemented with bounds checks.

## Known gaps — do not present as completed

- Eight catalogue effects remain planned and must not be addable as if they have working DSP.
- The full envisioned top panel (two speaker visuals, central yellow VU/multifunction display, previous/next screen navigation, tube lamps with smooth glow) is not present as a dedicated implemented control-deck feature in this baseline.
- The current parameter control bank is six encoders, not the planned ten.
- Some category entries are placeholders by design until their DSP exists.
- Actions/pluginval do not replace manual FL Studio verification. The user has given a brief positive impression of an earlier build, but no full current-build FL Studio regression checklist is confirmed.

## Required validation for every functional milestone

- Configure and build Windows x64 Release VST3.
- Run all CTest/DSP tests.
- Run pluginval at strictness level 5.
- Verify VST3 bundle structure and size ceiling (10,000,000 bytes).
- Run Microsoft Defender scan and retain hashes/provenance.
- At a release checkpoint, have the user test the exact artifact in FL Studio: load, editor open/close/resize, mono/stereo audio, controls/automation, bypass, save/reopen, and state restoration.

## Next implementation order

1. Preserve and verify the 12-effect baseline and library-to-DSP mapping; audit selector/navigation and state restoration.
2. Fix any concrete regressions without changing DSP behavior unnecessarily.
3. Add missing modules one at a time with independent tests and stable parameter/state integration (start with Compressor and Reverb; then Limiter and Stereo Width; vocal/restoration modules only with appropriate routing and quality).
4. Restore the planned Control Deck and ten-knob hardware layout after the existing UI remains stable.
5. Expand Skin Library presentation and categories without removing any of the 40 existing images or covering controls/display.

## Working rules

- No force-push, destructive reset, or unreviewed replacement of the project.
- Do not merge the recovery branch automatically into `main`.
- Never remove a working effect to make room for a new one.
- Do not label planned effects as implemented.
- Do not claim FL Studio compatibility until the exact build is tested in FL Studio.
- If work continues in a new chat, read this file first and inspect the latest branch head and Actions status before changing code.

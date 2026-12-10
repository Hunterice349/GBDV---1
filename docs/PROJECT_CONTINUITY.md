# GBDV-1 Project Continuity and Recovery Baseline

Stable foundation: `feature/gbdv-control-deck-rebuild-safe` at commit `a5eeef184e47416b6b11c26d1191b7ecd029719d`.
Latest completed control-deck commits before this VU milestone: `bbcc504bed7cfcf9924fc6f1235ce470c1e1ed44` (eight-knob alignment) and `6080ad149e0073acdd34383b15e873a2cb2a99ca` (Library / Chain / Engine OLED pages).
Both alignment validation runs #223/#224 and OLED validation runs #225/#226 passed. The user-confirmed FL Studio checkpoint remains #219 (`3164cb33ab7a4dd6c5bb3de9777a3795e40b46b3`).

Recovery work branch: `feature/gbdv-foundation-recovery`, created from that exact baseline. Do not modify `main`, the archived VST3 package, or the source baseline branch directly.

## Release priority

1. Windows x64 VST3 must load, open, close, resize, save/restore state, and pass audio in FL Studio.
2. Preserve plugin identity, JUCE/CMake configuration, APVTS parameter IDs, mono/stereo buses, state compatibility, signal routing, bypass, and all existing DSP.
3. Keep the existing multi-effect foundation. Do not replace it with a Drive-only prototype.
4. Only then add missing DSP modules and extend the UI/library.
5. Keep changes isolated, validate every stage in GitHub Actions, and do not call CI success an FL Studio test.

## Verified baseline inventory

- 20 catalogue entries across 9 categories.
- 13 real DSP effect indices are integrated into the signal chain:
  - Overdrive, Fuzz, Hard Clip
  - Amp & Dual Cabinet
  - Chorus, Phaser, Ring Modulator, Flanger, Tremolo, Vibrato, Delay
  - Parametric EQ, Compressor
- Registry status is explicit: 2 are marked user-tested (Overdrive, Fuzz), 11 are marked implemented but not user-tested, and 7 are planned (Reverb, Stereo Width, Vocal Pitch, Vocal Formant, Vocoder, Noise Reduction, Limiter).
- 10 chain slots and 10 physical slot footswitches.
- Current editor has 6 parameter encoders plus 2 navigation encoders (LIBRARY / CATEGORY and CHAIN SELECT), aligned on one horizontal axis in the latest UI commit.
- LIBRARY / CATEGORY browses categories and catalogue effects without changing the active chain; CHAIN SELECT chooses an installed chain effect and routes the six parameter encoders to it.
- There is no user-facing preset browser or preset workflow in the product design.
- Current project includes 40 embedded factory skin images in `assets/skins/inbox`, a Skin Gallery component, image validation, lazy preview decoding, and persistent UI skin/scale settings.
- Current workspaces: Pedalboard and Modular Rack.
- Current DSP stress tests cover the integrated modules across 8 kHz, 44.1 kHz, 96 kHz, and 192 kHz, including non-finite and extreme inputs.
- APVTS and custom UI/chain state restoration are implemented with bounds checks.

## Known gaps — do not present as completed

- Seven catalogue effects remain planned and must not be addable as if they have working DSP.
- The OLED Library is the effect catalogue, not the 40-image chassis-skin gallery. ALL CATEGORIES navigation browses category headers and individual effect entries; each effect entry displays its own pedal-style vector card, category, name, description, availability and an on-screen ADD/REMOVE action. Browsing does not change the active chain selection; CHAIN SELECT remains dedicated to installed effects. The separate SkinGalleryComponent owns the 40 factory chassis artworks and imported skin images. Chain shows installed signal-order nodes; Engine shows the 13-module status grid; VU Meter shows separate real post-chain L/R level bars and dB readouts; Spectrum shows 32 bands from a real 2048-point Hann-windowed FFT. VU and Spectrum use bounded/lock-free audio-to-UI telemetry; master bypass meters the pass-through signal. These are visual presentations of existing state/telemetry and do not alter the DSP graph.
- OLED frame visibility is a persistent UI preference, available from the editor's right-click interface menu; the screen content and layout remain unchanged when its bezel is hidden.
- The final chassis design has no decorative speaker visuals on the upper control deck. Cabinet speaker visuals belong only inside the Amp/Cab module.
- The eight rotary controls are two navigation selectors plus six effect-parameter encoders. The ALL CATEGORIES / LIBRARY and CHAIN SELECT navigation knobs are intentionally larger than the six parameter encoders; all eight remain horizontally aligned.
- Amp/Cab is currently one combined DSP module. It has a blended pair of tonal microphone paths and one shared position control; it does not yet provide two independently switchable, independently modelled microphones.
- The long-term amp/cab design calls for an Amp Head and Cabinet module in the signal chain, with two independently configurable mic channels (type, on/off, level/character, and stereo placement). These capabilities are planned, not complete.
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

1. Keep the recovered multi-effect foundation and verify library-to-DSP mapping, chain order, footswitches and state restoration.
2. Finish the OLED control deck in isolated stages: Library / Chain / Engine, real left/right VU telemetry, FFT-based Spectrum and a persistent hideable screen frame are implemented. Keep the eight aligned rotary controls unchanged.
3. Improve the pedalboard's physical module presentation while preserving all 10 chain slots, per-slot bypass, chain ordering and the existing 40 skins.
4. Evolve Amp/Cab into a genuinely modular Amp Head + Cabinet path, then implement two independently switchable and modelled microphones with independent mix/character and stereo placement. Preserve backward compatibility for existing cabinet parameters.
5. Add missing modulation/space/dynamics DSP (including Reverb, Limiter and Stereo Width) one isolated module at a time; planned catalogue entries must remain unavailable until real DSP and tests exist.
6. Expand Skin Library presentation and categories without removing any existing images or covering controls/display.

## Working rules

- No force-push, destructive reset, or unreviewed replacement of the project.
- Do not merge the recovery branch automatically into `main`.
- Never remove a working effect to make room for a new one.
- Do not introduce a preset browser or preset modes unless the user explicitly changes the product direction.
- No decorative speakers on the top deck; speaker visuals are permitted only as part of the Cabinet module.
- Do not describe the current blended cabinet mic paths as two independent microphones.
- Do not label planned effects as implemented.
- Do not claim FL Studio compatibility until the exact build is tested in FL Studio.
- If work continues in a new chat, read this file first and inspect the latest branch head and Actions status before changing code.

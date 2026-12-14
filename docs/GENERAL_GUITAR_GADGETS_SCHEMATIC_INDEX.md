# General Guitar Gadgets schematic index for the pedal archive

Research target: `feature/slot-runtime-implementation`  
Repository archive inventory source: `docs/PEDAL_EMULATION_RESEARCH.md`  
Purpose: link to original GGG pages/PDFs and record whether a GGG circuit is an exact match, a topology reference, or not applicable.

## Redistribution and source policy

General Guitar Gadgets explicitly permits linking to its pages/files but asks users not to republish copies of its files. Therefore this repository stores links and our own engineering notes, not mirrored GGG PDF files. Open the source links to download the current versions from GGG.

Main sources:
- GGG schematic index: https://generalguitargadgets.com/how-to-build-it/technical-help/schematics/
- GGG Fuzz Face FF5 project: https://generalguitargadgets.com/effects-projects/fuzz-tones/fuzz-faces/

## Archive device inventory and GGG match assessment

| Archive folder | Device identified in archive notes | GGG source / closest circuit | Match status and engineering note |
|---|---|---|---|
| ADSR | Pigtronix Attack Sustain | No direct GGG schematic identified | Envelope-controlled sustain/gain behavior; requires device-specific evidence. |
| AMP | NUX Amp Academy NGS-6 | No direct GGG schematic | Digital amp/cab modelling; analog pedal schematics are not a valid substitute. |
| Amp Bass | Tech 21 SansAmp Bass Driver DI v2 | GGG bass distortion projects are only broad topology references | Not an exact clone; preserve SansAmp voicing and controls from official docs/measurements. |
| Autotune | Mooer MVP1 Autuner | No direct GGG schematic | Digital pitch correction; needs algorithmic reference, not analog circuit tracing. |
| Chorus Flanger Phaser Tremolo Vibra Phase Liquid Auto Wah Stutt Ring Low Bit | AiTone AT-03 Modulation | GGG has separate chorus/flanger/phaser/tremolo projects; browse schematic index | These are topology references only. AT-03 is one multi-mode digital pedal, not a sum of the analog circuits. |
| Compressor | Warm Audio Pedal76 | GGG Orange Squeezer / DOD / Ross compressor projects are broad compressor references | Not an exact clone; Pedal76 is FET-style and needs its own topology/behavior evidence. |
| Delay | BOSS DD-8 | GGG AD3208 / PT80 analog echo projects are not equivalent | Digital delay; no exact GGG schematic match. |
| Delay 2 | BOSS DD-200 | No direct GGG schematic | Digital multi-mode delay; model algorithms from manuals and measured audio. |
| Distortion | AFOT Metal (archive describes it as Metal Muff-style) | GGG Big Muff family is a possible broad topology reference | Not confirmed as an exact Metal Muff schematic. Verify the actual pedal/revision before modelling. |
| Drive | Empress Effects Drive | No exact GGG schematic identified; GGG OC Dist / DOD Overdrive 250 / TS808 are only comparison circuits | Do not substitute one of these circuits. Preserve the Empress nine-control layout and research its own topology. |
| Drive 2 | Ibanez TS9 Tube Screamer | GGG Ibanez TS-808 Original / True Bypass | Close family reference; verify TS9 component/revision differences before claiming exactness. |
| Drive 3 | Wampler Tumnus (Klon-derived) | GGG Klon Centaur (Original Wiring / True Bypass Wiring) | Strong topology-family reference; verify Tumnus-specific changes. |
| EQ | MXR Six Band EQ | GGG Six Band Graphic EQ | Relevant circuit reference; compare band frequencies, gain range and input/output stages. |
| Exsp 1 | Electro-Harmonix Freeze | No direct GGG schematic | Digital audio capture/freeze; requires buffer/state algorithm, not an analog clone. |
| Filter | Moog MF-101 Lowpass Filter | GGG envelope-filter projects are not the same ladder filter | No exact match; use Moog manual and circuit-specific research. |
| Fuzz | Dunlop Fuzz Face Mini | GGG FF5 Germanium and Silicon versions | Relevant Fuzz Face family schematics; FFM2/FFM1 variants still require model/revision verification. |
| Fuzz 2 | Electro-Harmonix Soul Food | GGG Klon Centaur (Original Wiring / True Bypass Wiring) | Klon-derived topology reference; do not assume component-for-component identity. |
| Fuzz 3 | Electro-Harmonix Nano Big Muff Pi | GGG Big Muff versions (Green Russian, Ram's Head, Triangle, Violet Ram's Head, etc.) | Big Muff family references; identify the Nano revision before choosing component values. |
| Harmonaiser | Mooer MVP2 Harmonier | No direct GGG schematic | Digital harmonizer/pitch processing. |
| Looper | Mooer MVP3 Loopation | No direct GGG schematic | Digital recording/playback/overdub state machine. |
| Octo Fuzz | MXR BFG07 Octavio Fuzz (archive identification; revision unverified) | GGG octave projects: Ampeg Scrambler, Green Ringer, Foxx Tone Machine | Related octave-generation topologies only; not a verified Octavio clone. |
| Pitcher | Electro-Harmonix Pitch Fork+ | No direct GGG schematic | Digital polyphonic pitch shifting. |
| Reverb | BOSS RV-6 | GGG Digital Reverb / spring reverb projects are not equivalent | Digital multi-algorithm reverb; no exact GGG schematic. |
| Reverb 2 | BOSS RV-500 | No direct GGG schematic | Digital dual-engine reverb. |
| Reverb 3 | Strymon BigSky MX | No direct GGG schematic | Digital multi-engine/convolution-style reverb. |
| Ring Modulator | Moog MF-102 | No direct GGG schematic identified | Analog ring modulator/VCO/LFO; requires Moog-specific schematic/manual research. |
| Synth FX | BOSS SY-1 | No direct GGG schematic | Digital/polyphonic guitar synthesizer. |
| Tremolo | BOSS SL-2 Slicer | GGG tremolo circuits are not equivalent | Rhythmic slicing/gating, not ordinary amplitude tremolo. |
| Tuner | BOSS TU-3 | No direct GGG schematic | Pitch detection/mute/display; not a guitar effect audio clone. |
| Vocoder 1 | BOSS VO-1 | No direct GGG schematic | Vocoder/formant processing; digital signal-processing model required. |
| Vocoder 2 | Moog MF-107 FreqBox | No direct GGG schematic | This is a pitch-following oscillator/audio-rate modulation effect, not a conventional vocoder. |
| Wah-Wah | Dunlop Cry Baby GCB-95 | GGG Vox 847 Wah Wah is only a broad wah topology reference | Not an exact Cry Baby schematic; verify inductor, transistor and filter revisions. |
| Провода | Pedalboard patch cable artwork/reference | Not applicable | UI asset only; no DSP. |

## Fuzz Face FF5 files

GGG's FF5 page provides separate files for:
- Germanium Fuzz Face schematic, BOM and wiring/layout.
- Silicon Fuzz Face schematic, BOM and wiring/layout.
- Joe Gagan's Easy Face schematic, BOM and wiring/layout.
- Boutique Late 60s PNP and NPN versions.
- Boutique Early 70s version.
- PNP Germanium charge-pump wiring/instructions.

Project page (current downloads live here):  
https://generalguitargadgets.com/effects-projects/fuzz-tones/fuzz-faces/

The FF5 instructions identify the Early 70s Fuzz as a light-blue enclosure. This is a useful color clue for the blue/turquoise pedal recollection, but it does not prove that the archive's pictured pedal is that exact variant. Confirm against the original archive image before assigning it.

## DSP implementation rules

1. A schematic is not sufficient to claim a 100% sound match. Record exact circuit revision, component values, transistor/device type, supply voltage, control taper and loading.
2. Separate confirmed facts, traced circuit facts, measured audio behavior and engineering approximations.
3. For analog circuits, model the actual stages and frequency-dependent feedback/clipping behavior; do not use a generic waveshaper as a substitute.
4. For digital pedals, do not invent proprietary firmware. Implement a documented behavioral approximation and label it honestly.
5. Validate with level-matched DI captures, identical sample rate/input level/control positions, frequency response, transient/envelope response and repeatable A/B tests.
6. Keep every pedal instance's DSP and parameters independent in the slot runtime. Do not share one stateful DSP object across duplicate slots.

## Current conclusion

GGG is a valuable source for the archive's analog circuit families, especially Fuzz Face, Big Muff, Klon, Tube Screamer, graphic EQ, octave circuits, wah, compressors and modulation building blocks. It does not contain a complete exact schematic set for all 33 archive devices. Several archive pedals are proprietary digital units and must be researched and modelled separately.

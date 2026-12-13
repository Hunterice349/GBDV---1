# Pedal Archive — Research Inventory and Safe Emulation Plan

Branch reviewed: `feature/pedal-emulation-visual-unification`
Repository: `Hunterice349/GBDV---1`
Archive reviewed: `Pedal Skins.rar` (uploaded by the project owner)

## 1. Archive inventory

The archive contains 33 device folders with a PNG skin and a TXT description in each, plus a separate cable folder and a top-level prompt. The folder names are not all literal product names; several descriptions identify a particular commercial model, and some descriptions contain claims that still require independent verification.

| Archive folder | Device identified by its TXT description | Primary DSP family |
|---|---|---|
| ADSR | Pigtronix Attack Sustain | Envelope-triggered gain shaping / sustain |
| AMP | NUX Amp Academy NGS-6 | Digital amp modelling + cabinet IR |
| Amp Bass | Tech 21 SansAmp Bass Driver DI v2 | Analogue preamp / tone stack / speaker voicing |
| Autotune | Mooer MVP1 Autuner | Vocal pitch correction + delay/reverb |
| Chorus Flanger Phaser Tremolo Vibra Phase Liquid Auto Wah Stutt Ring Low Bit | AiTone AT-03 Modulation | Multi-algorithm digital modulation |
| Compressor | Warm Audio Pedal76 | FET compressor / limiter |
| Delay | BOSS DD-8 | Digital delay / looper modes |
| Delay 2 | BOSS DD-200 | Multi-algorithm digital delay |
| Distortion | AFOT Metal (described as Metal Muff-style) | Multi-stage distortion / tone network |
| Drive | Empress Effects Drive | Analogue overdrive / boost / tone shaping |
| Drive 2 | Ibanez TS9 Tube Screamer | Op-amp diode clipping / feedback filters |
| Drive 3 | Wampler Tumnus (Klon-derived) | Buffered clean blend + gain/clipping + tone shaping |
| EQ | MXR Six Band EQ | Graphic EQ |
| Exsp 1 | Electro-Harmonix Freeze | Digital sample capture / hold |
| Filter | Moog MF-101 Lowpass Filter | Moog ladder low-pass + envelope follower |
| Fuzz | Dunlop Fuzz Face Mini | Two-transistor fuzz |
| Fuzz 2 | Electro-Harmonix Soul Food | Klon-derived overdrive / clean blend |
| Fuzz 3 | Electro-Harmonix Nano Big Muff Pi | Cascaded transistor gain/clipping stages + passive tone |
| Harmonaiser | Mooer MVP2 Harmonier | Vocal/instrument pitch harmonizer |
| Looper | Mooer MVP3 Loopation | Digital looper / overdub / undo-redo |
| Octo Fuzz | MXR BFG07 Octavio Fuzz (model identification from archive; verify revision) | Fuzz + octave generation |
| Pitcher | Electro-Harmonix Pitch Fork+ | Polyphonic pitch shifting |
| Reverb | BOSS RV-6 | Multi-algorithm digital reverb |
| Reverb 2 | BOSS RV-500 | Dual-engine digital reverb |
| Reverb 3 | Strymon BigSky MX | Dual-engine reverb + convolution/IR |
| Ring Modulator | Moog MF-102 | Analogue ring modulator + carrier VCO + LFO |
| Synth FX | BOSS SY-1 | Polyphonic guitar synthesizer |
| Tremolo | BOSS SL-2 Slicer | Tempo-synchronised rhythmic gating / slicing |
| Tuner | BOSS TU-3 | Pitch detection / mute / visual tuner |
| Vocoder 1 | BOSS VO-1 | Vocoder / talk-box-style formant processing |
| Vocoder 2 | Moog MF-107 FreqBox | Pitch-following VCO / FM / audio-rate modulation (not a vocoder) |
| Wah-Wah | Dunlop Cry Baby GCB-95 | Inductor-based resonant active wah filter |
| Провода | Pedalboard patch cable artwork/reference | UI-only cable asset; no audio DSP |

## 2. Source quality and verification rules

The TXT files are useful project research notes, not manufacturer service manuals. Treat every numeric component value, schematic statement, circuit revision, and claimed clone relationship as provisional until corroborated.

Important examples:
- The archive's GCB-95 note describes 2N5457-class devices and a dry-signal blend. The independent ElectroSmash GCB-95 analysis instead lists MPSA13/MPSA18 bipolar transistors and documents an input buffer, active filter and output stage. Do not copy the archive's FET/dry-blend claims into the model without evidence.
- The archive's `Vocoder 2` folder identifies a Moog MF-107 FreqBox. That is a pitch-following oscillator/modulation instrument, not a conventional vocoder. Keep the hardware identity; correct the category.
- The `Tremolo` folder identifies a BOSS SL-2 Slicer. Its core behavior is rhythmic slicing/gating, not ordinary sinusoidal tremolo.
- Digital pedals such as DD-200, RV-500, BigSky MX, SY-1, VO-1, Pitch Fork+, and the Mooer vocal processors do not expose their complete proprietary firmware algorithms. A manual and a sound demo are not enough to claim bit-exact firmware recreation.

For each device, the research record must distinguish:
1. manufacturer-confirmed facts (manual, official product/support page);
2. independently traced/measured circuit facts (schematic, BOM, teardown, circuit analysis);
3. measured audio behavior (level-matched reference captures and repeatable test signals);
4. engineering approximation (clearly labelled, never presented as confirmed original design).

## 3. Research references gathered

### Circuit-level / analogue references
- ElectroSmash archive and circuit analyses: https://electrosmash.mas-effects.com/
- Tube Screamer analysis: https://electrosmash.mas-effects.com/tube-screamer-analysis.html
- Big Muff Pi analysis: https://electrosmash.mas-effects.com/big-muff-pi-analysis.html
- Cry Baby GCB-95 analysis: https://electrosmash.mas-effects.com/crybaby-gcb-95.html
- Independent GCB-95 schematic revision discussion: https://crybaby-schematic.blogspot.com/2023/03/crybaby-gcb-95-schematic-with-correct.html

### Manufacturer manuals / product documentation
- BOSS manuals index: https://www.boss.info/global/support/owners_manuals/
- BOSS DD-200 support/manuals: https://www.boss.info/global/support/by_product/dd-200/
- BOSS RV-500 product and algorithms: https://www.boss.info/global/products/rv-500/
- BOSS SY-1 product and sound families: https://www.boss.info/global/products/sy-1/
- BOSS VO-1 product and modes: https://www.boss.info/global/products/vo-1/
- Strymon manuals: https://www.strymoneurope.com/pages/manuals
- Strymon BigSky MX support: https://www.strymon.net/support/bigsky-mx/
- Strymon BigSky MX signal flow: https://www.strymon.net/faq/how-does-bigsky-mx-process-signal/
- Moog MF-101 manual: https://back.moogmusic.com/sites/default/files/2018-06/MF_101_Manual.pdf
- Moog MF-107 manual: https://api.moogmusic.com/sites/default/files/2018-09/mf-107%20user%20manual_web.pdf
- Moog MF-102S DSP plug-in manual (useful as a related implementation reference, not proof of the original MF-102 hardware circuit): https://moogconnect.net/m/mfs/mf-102s.html
- Tech 21 SansAmp product information: https://www.tech21nyc.com/products/sansamp-2/bassdriver-di/
- Tech 21 owner manuals: https://www.tech21nyc.com/support/
- Mooer MVP1 official page: https://www.mooeraudio.com/products/194.html
- Mooer MVP2 official page: https://www.mooeraudio.com/products/195.html
- Mooer MVP3 official page: https://www.mooeraudio.com/products/198.html
- Electro-Harmonix Freeze official page and sound clips: https://www.ehx.com/products/freeze/
- Warm Audio Pedal76 manual: https://assets.ctfassets.net/h4x5uvaoia7v/3vOjjtCddWQMSBhbRAJvPZ/e6095dd6fbad811ea57c443b2c55e144/Pedal76_WebManual-EU24.pdf

### DSP research
- Yeh & Smith, Wave Digital Filters for nonlinear circuit modelling (DAFx 2008): https://www.dafx.de/paper-archive/2008/papers/dafx08_04.pdf
- Applied Sciences review of amplifier modelling methods: https://www.mdpi.com/2076-3417/12/12/5894

## 4. Current plugin architecture — blockers before replacing the catalogue

Reviewed source files on the branch:
- `Source/PluginProcessor.h/.cpp`
- `Source/PluginStateSafety.h`
- `Source/FX/EffectRegistry.h/.cpp`
- `Source/FX/*DSP.h`
- `CMakeLists.txt`

Findings:
- The visible effect catalogue currently contains 20 generic entries; it is not the archive's 33-device catalogue.
- The processor routes only 13 integer effect identities (indices 0–12), not stable per-device IDs.
- The pedal chain has 10 slots.
- The chain validator rejects duplicate effect identities.
- DSP ownership is mostly one instance per effect type. Fuzz is the notable exception with 10 per-slot instances; Overdrive, Chorus, Hard Clip, Cabinet, EQ, Compressor and each PedalMod mode are shared single instances.
- Consequently, the current architecture cannot correctly host an arbitrary chain of 10 independent devices from a 33-device library, cannot host repeated copies of most devices, and cannot preserve independent parameter state per pedal instance.
- The current processor does not yet contain dedicated DSP engines for the majority of archive devices.

Do not solve this by simply adding 20 more catalogue labels or mapping multiple archive pedals to the same generic DSP. That would make the UI claim more than the audio engine actually implements.

## 5. Safe implementation sequence

1. **Research lock:** finish one evidence sheet per exact model and identify revision/variant. Mark unknowns explicitly.
2. **Stable pedal identity:** replace integer-only identity with stable IDs while retaining a legacy mapping for existing projects.
3. **Per-slot instance state:** every inserted pedal gets its own parameter state, DSP state, bypass, MIX and serialized identity. Preallocate DSP resources in prepareToPlay; do not allocate or lock on the audio thread.
4. **DSP by topology:** implement analogue circuits using component-informed models (WDF/state-space/nonlinear stages where appropriate); implement digital effects as separately validated algorithms. Use IR convolution only where the actual device model calls for it.
5. **Compatibility migration:** preserve old APVTS IDs and map legacy state into the new first-slot/legacy devices. Never discard unknown state properties.
6. **Reference validation:** compare level-matched output against original hardware/reference recordings using identical DI input, sample rate, gain staging and parameter positions. Record frequency response, latency, envelope, stereo behavior and null/error metrics.
7. **Integration gates:** unit tests, stress tests, state round-trip tests, Windows/Linux/macOS CI, pluginval, then manual FL Studio host test. Do not call a model “full” until its evidence and A/B criteria pass.

## 6. Baseline status at research start

Branch head reviewed: `0f0d26b2c4b177d4ebf22b0c525857f816b06008`.

The existing CI runs attached to that commit completed successfully:
- Windows x64 VST3 workflow run 533.
- Cross-platform DAW builds workflow run 18.

This is a baseline build result only. It does not validate the archive devices (which are not yet implemented), their sound fidelity, or interactive pedal insertion in FL Studio.

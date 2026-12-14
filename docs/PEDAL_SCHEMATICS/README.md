# Pedal schematic research archive — 24 models

**Branch:** `feature/slot-runtime-implementation`  
**Scope:** the 24 pedal models requested for the JUCE/C++ VST3 emulation research.  
**Purpose:** record exact-model schematic leads, close topology references, revision confidence, and what is still missing.

> This is a research index, not a bundle of copied third-party PDFs. It stores source links and original engineering notes. Copyrighted service documents and reverse-engineering files are not mirrored. A publicly reachable PDF is not automatically licensed for redistribution or commercial use.

## Status legend

- **EXACT SCHEMATIC** — a circuit diagram/service document for the named model was located; the exact hardware revision still must be matched to the physical unit.
- **PARTIAL SCHEMATIC** — a model-specific reverse-engineering schematic or incomplete circuit information exists, but completeness/revision is uncertain.
- **PCB REVERSE ENGINEERING** — model-specific board photos, component/codec identification or board tracing exists, but not a verified complete schematic.
- **SERVICE MANUAL ONLY** — official or credible model-specific user/service documentation exists, but no confirmed full circuit diagram.
- **NOT FOUND** — no sufficiently reliable model-specific circuit document found in this research pass. A related circuit is listed only if it is genuinely useful as a topology reference.

## 24-model research register

| # | Pedal | Status | Exact-model source / closest defensible reference | Revision / completeness / next action |
|---:|---|---|---|---|
| 1 | NUX Amp Academy NGS-6 | SERVICE MANUAL ONLY | [Official NUX support hub](https://www.nux.us/blogs/support/amp-academy-support-hub) — manuals, firmware and editor, not a schematic. | Digital amp/cab modeller. No close analog pedal schematic is valid. Need PCB front/back photos, DSP/codec identification, IR and I/O measurements. |
| 2 | Tech 21 SansAmp Bass Driver DI V2 | PARTIAL SCHEMATIC | [Independent V2 reverse engineering](https://kanengomibako.github.io/pages/00285.html); [independent clone-build discussion](https://toshi.life.coocan.jp/blog/index.cgi?mode=entry&no=324&ym=202509); [diyAudio V2 schematic attachment discussion](https://www.diyaudio.com/community/threads/sansamp-bass-driver-di-with-erratic-noise.391251/); [YouTube: Bass Stuff — V2 demo](https://www.youtube.com/watch?v=aPQOI3ggVxg); [official Tech 21 video index](https://www.tech21nyc.com/tech-21-videos/). | Actual V2 tracing/board images reported; author warns schematic may contain errors and prohibits commercial use. Not an official Tech 21 service schematic. Preserve as a research lead only; do not reuse commercially without permission. |
| 3 | Mooer MVP1 Autuner | SERVICE MANUAL ONLY | [Official MVP1 product/manual page](https://www.mooeraudio.com/products/194.html). | Digital vocal pitch correction/synth plus delay/reverb. No circuit schematic or algorithm source found. Need board/codec/DSP evidence and controlled vocal test captures. |
| 4 | JOYO AITONE AT-03 Modulation | SERVICE MANUAL ONLY | [AT-03 manual](https://manuals.plus/ae/1005010536309817). GGG individual chorus/flanger/phaser/tremolo circuits are **not** an equivalent schematic. | Manual describes 11 digital modulation programs and controls. No model-specific schematic confirmed. Do not combine unrelated analog circuits and call it an AT-03 schematic. |
| 5 | Warm Audio Pedal76 | SERVICE MANUAL ONLY | [Official product/manual page](https://warmaudio.com/pedal76); [official manual PDF](https://assets.ctfassets.net/h4x5uvaoia7v/3vOjjtCddWQMSBhbRAJvPZ/e6095dd6fbad811ea57c443b2c55e144/Pedal76_WebManual-EU24.pdf). Closest topology reference: classic 1176-style FET limiting amplifier, **not** a Pedal76 schematic. [YouTube: Kenyon Reed hands-on demo](https://www.youtube.com/watch?v=tb6NvBl-SXo); [TheSuperFunAwesomeHappyTimePedalShow — controls and compression behavior](https://www.youtube.com/watch?v=msWH-tAplIs). | Official manual describes FET compressor and custom transformer. No exact Pedal76 circuit/BOM/PCB tracing confirmed. Videos are useful for control interaction, gain staging and compression listening only; they do not establish component values or a circuit trace. Need inspect actual unit and measure sidechain, FET bias, transformer and attack/release behavior. |
| 6 | BOSS DD-8 | SERVICE MANUAL ONLY | [Official DD-8 support/manuals](https://www.boss.info/global/support/by_product/dd-8/). BOSS DD-7/DD-200 diagrams, if found, are not exact substitutes. | Digital delay. No DD-8 circuit diagram confirmed. Need board revision, converter/DSP identification, latency and mode-by-mode impulse/audio captures. |
| 7 | BOSS DD-200 | SERVICE MANUAL ONLY | [Official DD-200 support](https://www.boss.info/global/support/by_product/dd-200/). | Digital multi-mode delay. No full schematic or DSP algorithm documentation confirmed. Use published specifications and measured mode-specific responses; do not borrow DD-8/DD-7 circuitry. |
| 8 | AFOT Heavy Metal Distortion (AFOT-LTL-03) | NOT FOUND | [Model identification and feature listing](https://manualsee.com/product/afot-heavy-metal-distortion-guitar-pedal_2700); [second listing with same manufacturer part number](https://www.cart2india.com/distortion-overdrive/afot-heavy-metal-distortion-guitar-pedal-realize-the-sounds-of-metal-rock-and-punk-muff-top-boost-distortion-guitar-effect-pedal-with-80s-or-90s-metal-sounds-and-earphone-useable-output-ture-bypass/00000000004394780019). Big Muff / Metal Muff schematics are **not** confirmed matches. | Identity narrowed to AFOT-LTL-03, six controls (Treble, Mid, Bass, Boost, Vol, Dist) and headphone output are reported by retailer/manual listings. No model-specific schematic, verified PCB photos or component trace found. Treat listed specs as secondary-source leads until checked against the actual unit. |
| 9 | Empress Effects Drive | NOT FOUND | [Official Drive support/manual hub](https://empresseffects.com/blogs/support-drive); [manual copy with signal-flow block diagram](https://www.manualslib.com/manual/4548079/Empress-Effects-Drive.html); [Empress product page](https://empresseffects.com/products/drive); [YouTube: Landon Bailey — pedal walkthrough and four settings](https://www.youtube.com/watch?v=kVq6DsUGcF4); [Gearaffe video index](https://www.gearaffe.com/p/drive) with demos by Mike Hermans, Bass Stuff and Empress Effects. | Analog asymmetrical hard-clipping overdrive. Manual block diagram identifies pre-OD gain/mid shaping, overdrive, post-OD bass/treble EQ, boost, clean/overdriven blend and gate; it is **not** a component-level schematic. Manufacturer's design story traces the starting point to Germ Drive patched into a Heavy Menace prototype. Preserve the nine front-panel controls and two footswitches shown in the reference image; next need PCB photos, IC/transistor markings and circuit tracing. |
| 10 | Electro-Harmonix Freeze | PCB REVERSE ENGINEERING | [Freeze revision history and board/component analysis](https://stompboxelectronics.com/2023/03/11/a-brief-history-of-the-ehx-freeze-versions/). | Model-specific EC-D68 revisions B/C/J are documented with PCB photos and processor/codec changes. This is valuable board reverse engineering, not a verified complete schematic. Match the physical PCB revision first; capture hold/release behavior and latency. |
| 11 | Moog MF-101 | EXACT SCHEMATIC | [MF-101 schematic PDF](https://schematicsonline.com/wp-content/uploads/2022/11/Moog-MF-101-Low-Pass-Filter.pdf); [SynthXL MF-101 documents](https://www.synthxl.com/moog-mf-101/); [YouTube demo index](https://www.gearaffe.com/p/mf-101) includes BassTheWorld, Sweetwater/Daniel Fisher and Bass Stuff. | Reported drawing 300012, revision 11-320C, dated February 2003. Full diagram lead; compare PCB identifiers and component population against the target unit before claiming exact revision match. |
| 12 | Mooer MVP2 Harmonier | SERVICE MANUAL ONLY | [Official MVP2 page and manual downloads](https://www.mooeraudio.com/products/195.html). | Digital harmony/pitch processing and reverb. No circuit schematic or algorithm source found. Need board/DSP evidence, pitch tracking/latency tests and interval-specific captures. |
| 13 | Mooer MVP3 Loopation | SERVICE MANUAL ONLY | [Official MVP3 page and manual downloads](https://www.mooeraudio.com/products/198.html). | Digital looper with memory, overdub and reverse functions. No schematic found. Need storage/codec architecture and loop timing, overdub, undo/redo and latency measurements. |
| 14 | Electro-Harmonix Pitch Fork+ | SERVICE MANUAL ONLY | [Official EHX Pitch Fork+ manual PDF](https://www.ehx.com/wp-content/uploads/2021/01/pitch-fork-plus-manual.pdf). | Manual confirms two independent pitch-shifting engines and routing/control modes, but is not a schematic. No exact board tracing confirmed. Need PCB photos, DSP/codec identification and polyphonic test corpus. |
| 15 | BOSS RV-6 | EXACT SCHEMATIC | [RV-6 service manual PDF](https://stompboxelectronics.com/wp-content/uploads/2024/07/BOSS-RV6.pdf). | Service document dated August 2015 includes circuit diagrams and board sections. Main digital board diagram is present. Verify board revision against physical unit; third-party hosted copy, redistribution rights not established. |
| 16 | BOSS RV-500 | SERVICE MANUAL ONLY | [Official RV-500 support](https://www.boss.info/global/products/rv-500/support/). | Official manuals, firmware, editor and MIDI docs; no verified complete circuit diagram found. Specs identify 96 kHz / 32-bit processing, but this does not reveal the algorithms. Need PCB/codec evidence and stereo impulse captures. |
| 17 | Strymon BigSky MX | NOT FOUND | [Official BigSky MX support](https://www.strymon.net/support/bigsky-mx/); [official Rev B manual/specifications](https://www.strymon.net/manuals/BigSky_MX_UserManual_RevB.pdf); [independent technical review with processor/converter details](https://www.proaudio.tech/reviews/strymon-bigsky-mx?format=pdf&tmpl=component); [YouTube: Devin Belanger — dual engines, IR engine and freeze/infinite mode](https://www.youtube.com/watch?v=OvdOILCFbqU); [YouTube: Kenji Suzuki — dual-engine and IR demos](https://www.youtube.com/watch?v=f-AMSHYf0i4). | No verified full schematic or PCB trace found. Confirmed design facts from documentation: 800 MHz tri-core ARM, 32-bit floating-point DSP, 24-bit/96 kHz converters (independent review), analog dry path, discrete JFET input stage, stereo I/O, and dual-reverb routing. Official support explains distinct stereo processing paths for newer MX engines. Use these as architectural constraints, not as proof of the internal algorithm or a substitute schematic. Need actual PCB teardown and matched stereo captures. |
| 18 | Moog MF-102 Ring Modulator | EXACT SCHEMATIC | [MF-102 schematic/service material](https://www.synthxl.com/moog-mf-102/); [Moogerfooger schematic index discussion](https://www.madbeanpedals.com/forum/index.php?topic=32775.0); [YouTube demo index](https://www.gearaffe.com/p/mf-102-ring-modulator) includes Pedal of the Day, Leon Todd and Dennis Kayzer. | Reported drawing/board reference 11-330D, dated 1 November 2002. Verify revision against hardware. Analog ring-modulator/VCO/LFO topology can be modelled stage by stage. |
| 19 | BOSS SY-1 | SERVICE MANUAL ONLY | [Official SY-1 support/manuals](https://www.boss.info/global/support/by_product/sy-1/). | Digital/polyphonic synth. No verified schematic or DSP architecture found. Need per-voice behavior, envelope response, tracking, latency and spectral captures. |
| 20 | BOSS SL-2 Slicer | SERVICE MANUAL ONLY | [Official SL-2 support](https://www.boss.info/global/products/sl-2/support/). | Digital rhythmic slicer/gate. Ordinary tremolo schematics are not a close substitute. Need pattern timing, gate curves, stereo motion and sync measurements. |
| 21 | BOSS TU-3 | EXACT SCHEMATIC | [TU-3 service manual PDF](https://stompboxelectronics.com/wp-content/uploads/2024/07/BOSS-TU-3-Service-Manual.pdf). | Service notes reportedly include circuit diagrams, PCB drawings, parts list and test mode. Verify the target board revision. Tuner display/tracking is not a conventional audio effect model. |
| 22 | BOSS VO-1 | SERVICE MANUAL ONLY | [Official VO-1 support/manuals](https://www.boss.info/global/support/by_product/vo-1/). | Vocoder/formant processing. No verified full schematic or algorithm documentation found. Need carrier/modulator routing, envelope bands, latency and speech/music test captures. |
| 23 | Moog MF-107 FreqBox | PARTIAL SCHEMATIC | [MF-107 schematic/service material](https://www.synthxl.com/moog-mf-107/). Official manual/block description should be paired with the schematic lead. | Model-specific schematic lead found, but revision/completeness not independently verified. Not a conventional vocoder; it uses oscillator/audio-rate modulation behavior. Match revision and verify oscillator tracking/drive/VCA paths. |
| 24 | Dunlop Cry Baby GCB-95 | PARTIAL SCHEMATIC | [ElectroSmash GCB-95 circuit analysis](https://electrosmash.com/crybaby-gcb-95.html); [GCB-95 board/layout reference](https://github-wiki-see.page/m/drlholloway/guitar-effects-layouts/wiki/EfektPol-Dunlop-GCB-95). | Model-specific circuit analysis/layout exists, but board revisions differ. Rev F and later reportedly add an input buffer. Confirm PCB revision, inductor and transistor types before modelling. |


## YouTube research references

YouTube is now included as a separate evidence layer. These videos are useful for hearing control ranges, mode transitions, stereo behavior, noise, bypass behavior and comparing repeatable knob settings. **A demo or review is not a schematic** and cannot establish component values, circuit topology or exact hardware revision. Give teardown/repair videos higher technical weight only when the PCB and component markings are clearly visible.

| Pedal | Video reference | What to extract |
|---|---|---|
| Empress Effects Drive | [Landon Bailey — four settings and controls](https://www.youtube.com/watch?v=kVq6DsUGcF4) | Parallel overdrive, Brit-ish Lead, Broken Transistor and Fuzzy modes; VU response and control interaction. |
| Strymon BigSky MX | [Devin Belanger — dual engines and IR engine](https://www.youtube.com/watch?v=OvdOILCFbqU); [Kenji Suzuki — dual reverb demonstration](https://www.youtube.com/watch?v=f-AMSHYf0i4) | Dual-engine routing, IR mode, freeze/infinite behavior, stereo tails and comparison with earlier BigSky. |
| Tech 21 SansAmp Bass Driver DI V2 | [Bass Stuff — V2 demo](https://www.youtube.com/watch?v=aPQOI3ggVxg); [Tech 21 official video index](https://www.tech21nyc.com/tech-21-videos/) | EQ range, drive/blend response and DI/preamp voicing. Pair listening with the independent V2 reverse-engineering schematic; do not treat demo audio as circuit proof. |
| Warm Audio Pedal76 | [Kenyon Reed — hands-on demo](https://www.youtube.com/watch?v=tb6NvBl-SXo); [TheSuperFunAwesomeHappyTimePedalShow](https://www.youtube.com/watch?v=msWH-tAplIs) | Compression depth, drive switch, output behavior and practical control ranges. No circuit trace is shown. |
| Moog MF-101 | [Gearaffe MF-101 video index](https://www.gearaffe.com/p/mf-101) | Envelope follower response, cutoff/resonance range and filter character; includes Sweetwater/Daniel Fisher and BassTheWorld references. |
| Moog MF-102 | [Gearaffe MF-102 video index](https://www.gearaffe.com/p/mf-102-ring-modulator) | Carrier/LFO behavior and modulation range; includes Pedal of the Day, Leon Todd and Dennis Kayzer references. |

### YouTube evidence rules

1. Keep video URLs and the creator/channel name; record title, publication date and relevant chapter timestamps where available.
2. For DSP emulation, prefer clean isolated demos, fixed settings, dry/wet comparisons and stereo recordings. Record source instrument, tuning, pickup, interface, sample rate and gain when disclosed.
3. For circuit research, prefer teardown, repair, oscilloscope, schematic walkthrough and PCB-revision videos over ordinary sound demos.
4. Never infer a 100% match from a YouTube audio stream: platform processing, recording chain, playing differences and loudness normalization can alter comparisons.
5. Do not download or mirror videos/audio into the repository. Store links and our own observations only.

## Important close-reference decisions

1. **Do not force a substitute for digital pedals.** An analog chorus, delay, wah or reverb circuit is not a close schematic for a proprietary digital multi-effect. For digital pedals, the closest useful technical reference is often a board teardown plus measured input/output behavior, not a different pedal schematic.
2. **Pedal76:** 1176-style FET compressor topology is a functional family reference only. It is not proof of the Pedal76's exact circuit.
3. **Empress Drive:** the manual's signal-flow diagram and Germ Drive/Heavy Menace development history are useful reconstruction clues, but do not reveal component values or justify calling any generic overdrive schematic an exact clone.
4. **AFOT-LTL-03:** product identity is now narrowed, but no matching schematic/PCB trace is confirmed. Do not substitute Big Muff or Metal Muff without tracing evidence.
5. **SansAmp V2:** reverse-engineered model-specific schematic is a strong technical lead, but its author explicitly disallows commercial use and warns of possible errors.
6. **Freeze:** board-level reverse engineering is now confirmed for multiple EC-D68 revisions; do not describe it as a complete schematic.
7. **Moog MF-101/MF-102:** use their model-specific circuit documents, not generic filter/ring-modulator circuits.

## Source and licensing policy

- Prefer manufacturer-hosted manuals and service documents.
- For third-party hosted service PDFs, record the source URL and document identifier; do not assume permission to republish.
- For GGG, link to the original project/download page rather than copying its files into this repository.
- The SansAmp V2 reverse-engineering author explicitly states that commercial use is prohibited.
- DIY layouts with non-commercial/share-alike terms must not be used in a commercial VST3 without separate permission.
- This folder contains references and original notes only. It does not contain third-party schematic scans.

## Data required before DSP implementation

For every physical unit, record:
- exact model suffix, serial/date code, PCB name/revision and both-side PCB photos;
- all IC, transistor, diode, inductor and transformer markings;
- component values where legible and any factory modifications;
- power rail voltages and current draw;
- input/output impedance, nominal/max levels and bypass path;
- matched dry DI and processed recordings at fixed sample rate, input level and knob positions.

For analog models, additionally measure frequency response, clipping threshold/shape, bias dependence, control taper, noise and intermodulation. For digital models, measure latency, sample-rate behavior, stereo correlation, impulse response, modulation timing, pitch tracking and mode-specific response.

**No 100% sound-match claim is justified by schematic availability alone.** A model must be validated against repeatable recordings from the original pedal with level matching and identical settings.

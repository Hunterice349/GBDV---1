# Model-by-model notes and reconstruction decisions

This file is deliberately conservative. It records confirmed leads separately from missing evidence. “Known” does not mean “fully reverse engineered”.

## Digital / DSP-oriented models

### 1. NUX Amp Academy NGS-6
Official product/support documentation and a teardown video are available. The previously collected component references identify TI PCM1840 ADC and AKM AK4454 DAC; NXP RT is described as the processor family, but the exact part number is not confirmed. Do not guess it. Next: inspect high-resolution frames, record package marking only if legible, then build input/output and IR measurements.

### 3. Mooer MVP1 Autuner
Official product/manual material describes vocal pitch correction/synth functions and time-based effects. No exact PCB or schematic is confirmed. Next: characterize pitch tracking, correction speed, key/scale behavior, latency, vocal synth modes and wet/dry routing from repeatable tests.

### 4. JOYO AITONE AT-03
Manual documents 11 digital modulation modes, per-mode CTRL assignments, Tap Tempo and Series/Parallel routing. This is a functional specification, not a component schematic. Next: capture each mode with fixed input and parameter sweeps; estimate modulation waveform, rate, depth, feedback and stereo routing.

### 6. BOSS DD-8
Official documentation describes delay modes and looping. DD-7 service material is a comparison source only and must not be relabelled as DD-8. Next: record mode-specific impulse responses, delay-time accuracy, feedback decay, modulation and loop behavior.

### 7. BOSS DD-200
Official material documents multi-mode delay and high-resolution processing. Published sample-rate/bit-depth specifications do not reveal internal DSP algorithms. Next: capture each mode, clock behavior, modulation, feedback saturation and latency.

### 12. Mooer MVP2 Harmonier
Official documentation describes harmony intervals, key selection and reverb. No exact PCB/DSP identification. Next: build a chromatic/polyphonic pitch test corpus and measure interval accuracy, tracking latency, voice count and reverb routing.

### 13. Mooer MVP3 Loopation
Official documentation describes looping, overdub, reverse, undo/redo and memory slots. Next: measure loop quantization, start/stop latency, overdub gain, undo/redo semantics, reverse boundaries and storage behavior.

### 14. Electro-Harmonix Pitch Fork+
Official manual describes two pitch engines and routing modes. No exact PCB trace. Next: test single-note and polyphonic material, interval transitions, glissando, latency, stereo routing and dual-engine interaction.

### 16. BOSS RV-500
Official manuals/editor/MIDI documentation are available. No verified full schematic. Next: capture stereo impulse responses, decay envelopes, modulation, pre-delay and dual-engine routing. Avoid claiming algorithm identity from mode names alone.

### 17. Strymon BigSky MX
Official documentation describes dual reverb engines, routing, IR loading and differences between stereo processing paths. No verified MX PCB/schematic is in this archive. Original BigSky hardware is not an acceptable substitute. Next: independently model measured stereo behavior, IR convolution, dual-engine serial/parallel/split routing and freeze/infinite behavior.

### 19. BOSS SY-1
Official manuals and sound list are available. A repair discussion mentions a ribbon-cable issue, but it is anecdotal and does not establish a full board layout. Next: capture each voice family, envelope response, pitch tracking, latency and polyphonic behavior.

### 20. BOSS SL-2 Slicer
Official documentation and editor/preset research are available. Next: measure pattern step timing, gate envelope, accent behavior, tap/tempo sync, stereo panning and pattern transitions.

### 22. BOSS VO-1
Official documentation confirms four broad voice modes and external routing features. Next: create speech and instrument carrier/modulator test sets; measure envelope bands, formant response, noise handling and latency.

## Analog / circuit-oriented models

### 2. Tech 21 SansAmp Bass Driver DI V2
A model-specific independent reverse-engineering source and board evidence were previously located. The author warns that the schematic may contain errors and explicitly prohibits commercial use. Keep it as a research pointer only. Do not copy or implement its restricted schematic in a commercial product without permission. Independent measurements and clean-room reconstruction are the path forward.

### 5. Warm Audio Pedal76
Official documentation describes a FET compressor and CineMag transformer. A classic 1176-family circuit is only a broad topology reference, not the exact Pedal76 schematic. Next: measure attack/release curves, ratio knees, detector behavior, FET gain reduction, transformer saturation and output stage. Record actual PCB markings if a physical unit becomes available.

### 8. AFOT Heavy Metal Distortion AFOT-LTL-03
Exact model identity and control descriptions are secondary-source leads; the relationship to Rowin LTL-03 revisions remains unproven. Do not substitute Big Muff/Metal Muff circuits. Next: inspect the exact unit, photograph both PCB sides, identify all semiconductors and trace the tone/boost network.

### 9. Empress Effects Drive
The manual block diagram describes pre-drive mid shaping, overdrive, post-EQ, clean blend, boost and gate. This is a signal-flow map, not a component-level schematic. A reported Mid Freq potentiometer production issue is a reliability note, not a desired emulation feature. Do not use ZOIA or Bass Compressor PCB images as Drive evidence. Next: reconstruct each block from controlled measurements.

### 10. Electro-Harmonix Freeze
Board reverse-engineering references exist for EC-D68 revisions B/C/J. Component/codec reports differ between some sources, so revision-specific physical markings must win. This is not a complete schematic. Next: capture both PCB sides for the exact revision and verify codec markings before circuit/DSP assumptions.

### 11. Moog MF-101 Lowpass Filter
A model-specific schematic lead exists. Match drawing/revision to the physical unit before treating component values as exact. Next: model ladder/filter response, resonance, envelope follower and control interaction.

### 15. BOSS RV-6
A model-specific service-document lead includes circuit diagrams. Confirm hardware revision and rights before redistributing any scan. Next: compare PCB identifiers and measure mode-specific decay, modulation, pre-delay and stereo behavior.

### 18. Moog MF-102 Ring Modulator
A model-specific schematic/service-document lead exists. Confirm revision before component-level modelling. Next: reconstruct carrier oscillator, LFO, multiplier/ring modulator and mix stages.

### 21. BOSS TU-3
A model-specific service-manual lead includes circuit/PCB/parts information. Confirm exact board revision. Tuner tracking and display are not a conventional audio effect; separately characterize buffer/bypass behavior.

### 23. Moog MF-107 FreqBox
A model-specific schematic lead exists, but completeness and revision need verification. Next: focus on oscillator tracking, audio-rate modulation, drive and VCA response.

### 24. Dunlop Cry Baby GCB-95
A model-specific circuit analysis and layout reference exist, but GCB-95 revisions differ. Rev F and later buffer differences have been reported. Next: photograph the exact PCB, identify inductor/transistors and measure sweep/Q/loading.

## Shared reconstruction data required

For every physical unit: exact model suffix, serial/date code, PCB name/revision, both PCB sides, IC/transistor/diode/inductor/transformer markings, power rails, current draw, I/O levels and impedances, bypass path, and matched dry/processed recordings with fixed sample rate and control positions.

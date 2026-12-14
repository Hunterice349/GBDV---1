# Independent reconstruction specification — AFOT Heavy Metal Distortion AFOT-LTL-03

**Status:** identity unresolved; functional design target only.  
**Evidence class:** model-name/retailer leads and a separate Rowin LTL-03 product page.  
**Critical warning:** AFOT-LTL-03 and Rowin LTL-03 may be related, rebranded or different revisions; equivalence is NOT established. Do not merge their specifications until the exact physical unit/label/PCB is checked.

## Evidence and identity conflict

Rowin's current product page for SKU LTL-03 describes a six-control metal distortion with VOL, TOP BOOST, TREBLE, MID, BASS and DIST; independent BOOST and BYPASS footswitches; IN, OUT1/OUT2, headphone output and 9 V DC:
- https://www.rowinmusic.com/products/ltl-03-metal-distortion-guitar-pedal

A separate Rowin mobile product page reports two 1/4-inch inputs, two outputs, 470 kΩ input impedance, 100 Ω output impedance, 44.1 kHz / 24-bit, 105 dB dynamic range and 100 mA:
- https://m.rowinmusic.com/pd.jsp?desc=false&mid=3&pid=242

These descriptions conflict with earlier retailer descriptions that called the pedal analog/true-bypass. The digital specifications and the six-knob current product page may not describe the same hardware revision or product variant. Therefore **do not assert analog or digital architecture for the AFOT unit** yet.

## Functional control model (provisional)

- DIST: nonlinear drive amount.
- BASS / MID / TREBLE: three-band tone shaping; exact pivot frequencies, Q, slopes and order unknown.
- TOP BOOST: independent high-gain boost stage amount.
- VOL: output level.
- BOOST footswitch: toggles boost stage.
- BYPASS footswitch: effect enable/bypass.
- OUT1/OUT2 and headphone output: listed on Rowin current product page; exact routing, stereo behavior and cabinet/headphone filtering unknown.

## Two implementation hypotheses — keep separate

### Hypothesis A: analog circuit
If the exact unit is verified analog, begin with:
Input buffer -> pre-emphasis / gain -> asymmetric or hard/soft clipping stages -> three-band EQ -> boost routing -> output driver. This is only a generic high-gain pedal starting point, not an asserted original topology.

### Hypothesis B: digital processor
If the exact unit is verified digital, begin with:
Input conditioning -> ADC -> gain/anti-aliasing -> nonlinear distortion -> 3-band EQ -> boost routing -> output/headphone paths -> DAC. Use the reported 44.1 kHz / 24-bit / 105 dB only if the physical model/revision matches the source. Determine whether OUT1/OUT2 are stereo, dual mono or parallel taps.

Do not combine A and B into a hybrid design without evidence.

## Minimum identification package

Before choosing the architecture, obtain:
1. Clear top/bottom photos of the exact AFOT unit, brand/model label, serial and all I/O.
2. Both sides of every PCB, connector wiring and PCB silkscreen/revision.
3. Legible markings for every IC, transistor, diode, op-amp, codec, memory and regulator.
4. Power polarity, current draw and startup behavior.
5. Confirm whether headphone output is direct, filtered, cabinet-simulated or digitally processed.
6. Test bypass: mechanical true bypass, relay, buffered analog or DSP bypass.

## Black-box test plan

- Sweep DIST at three input levels; capture waveform and harmonic spectrum.
- Sweep each EQ control separately with logarithmic sine sweep; estimate center/corner frequencies and gain.
- Compare BOOST off/on at equal output loudness; determine whether boost is pre- or post-distortion.
- Compare OUT1/OUT2 and headphone output with mono and stereo test signals.
- Measure latency; a repeatable non-zero conversion latency is evidence for digital processing but is not sufficient alone.
- Measure bypass path, noise floor, clipping ceiling and inter-channel crosstalk.

## First clean-room prototype after identity is fixed

Build a generic high-gain metal distortion with independently tunable clipping, 3-band EQ, boost and output stage. Store the model as **AFOT-LTL-03 approximation** only after the actual AFOT unit is identified. If Rowin LTL-03 is the only accessible target, label it **Rowin LTL-03 approximation**, not AFOT.

## Current decision

No original AFOT PCB, verified schematic or reliable AFOT-to-Rowin hardware equivalence is available in this archive. The next useful input is an exact-unit photo set or measured audio—not another broad search for "LTL-03".

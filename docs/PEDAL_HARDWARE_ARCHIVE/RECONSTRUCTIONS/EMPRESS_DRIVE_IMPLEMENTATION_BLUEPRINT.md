# Empress Drive — clean-room circuit and DSP implementation blueprint

**Revision:** 0.1  
**Status:** proposed independent implementation; not a recovered factory schematic.  
**Dependency:** EMPRESS_DRIVE.md.  
**Restriction:** no unverified component values or claims of 1:1 circuit topology.

## 1. Functional circuit concept

The following is a functional analog-equivalent schematic expressed as stages. It is suitable for a new implementation and for later conversion into a SPICE model after measured data is available.

```text
J1 INPUT
  |
  +-- RIN / input protection (values TBD from impedance/noise measurements)
  |
  +-- U1A high-impedance buffer
  |
  +-- U1B active peaking EQ (MID FREQ + MID LEVEL)
  |
  +-- SW BOOST PRE? ---- GBOOST_PRE ----+
  |                                     |
  +-------------------------------------+
  |
  +-- U2A variable-gain stage (GAIN)
  |
  +-- D1/D2 nonlinear clipping network (candidate asymmetric soft clip)
  |      [topology and device values TBD by transfer-curve fitting]
  |
  +-- CLEAN PATH BUFFER --------------------------+
  |                                               |
  +-- DRIVE PATH LEVEL ---------------------------+--> MIX SUM
                                                     |
                                                     +-- U3A BASS shelf
                                                     |
                                                     +-- U3B TREBLE shelf
                                                     |
                                                     +-- SW BOOST POST? -> GBOOST_POST
                                                     |
                                                     +-- adaptive gate / mute control
                                                     |
                                                     +-- U4 output buffer
                                                     |
                                                   J2 OUTPUT
```

This diagram represents functions, not the original Empress circuit. The gate may be implemented as a control-voltage/VCA stage in analog hardware or as a smoothed gain envelope in DSP. Exact switch order must be verified against the official block diagram and hardware behavior.

## 2. Analog-equivalent stage design targets

| Stage | Required behavior | Values still to determine |
|---|---|---|
| Input | high input impedance, low noise, adequate headroom | input R/C, protection, buffer device |
| Mid EQ | sweep 200 Hz–2.5 kHz; adjustable boost/cut | Q, gain curve, topology |
| Gain | variable pre-clipping gain | range taper, maximum internal level |
| Clipper | controlled harmonics and compression | diode/transistor type, bias, feedback |
| Clean blend | phase-coherent dry/wet blend | summing topology, level law |
| Bass/Treble | active shelves, nominal pivots 200 Hz / 2 kHz | slope, Q, maximum gain |
| Boost | 0–30 dB at selected pre/post position | gain law, switching transient |
| Gate | adaptive noise reduction without truncating notes | detector, threshold, hysteresis, timing |
| Output | low output impedance, stable load drive | output stage, current limit |

No resistor/capacitor values should be copied from unrelated Empress products or generic overdrive schematics.

## 3. DSP processing contract

Recommended initial sample-processing order:

1. Sanitize input (replace non-finite samples with zero; track diagnostic count).
2. Input gain/headroom stage.
3. Smoothed pre-drive mid peaking EQ.
4. Optional pre-boost.
5. Drive gain.
6. Oversampled nonlinear stage (start 4x; compare 2x/4x/8x CPU and aliasing).
7. Latency-aligned clean/drive blend.
8. Smoothed bass and treble shelves.
9. Optional post-boost.
10. Adaptive gate with envelope, hysteresis, hold and release.
11. Output gain and conservative safety protection.
12. Finite-value check and output.

Oversampling is an implementation choice, not a claim about the pedal's analog circuit. The host-visible dry/wet Mix should retain classic parallel dry/wet semantics; the pedal's internal clean/drive Blend is a separate control.

## 4. Nonlinear stage fitting

Do not choose a final waveshaper by ear alone. Capture static transfer data with a low-frequency sine and a 1 kHz sine at multiple input amplitudes. Fit candidate models:
- asymmetric soft clipper;
- biased tanh / rational saturation;
- diode-like exponential knee approximation;
- two-stage clipping with different thresholds.

Compare:
- input/output transfer curve;
- 2nd–10th harmonic levels;
- intermodulation on two-tone input;
- crest factor and output level;
- spectral change as Gain and Mid EQ vary.

Use a monotonic bounded curve unless measured data clearly indicates hysteresis or memory effects. Compensate output loudness only for A/B comparison, not by silently changing the user's Output control.

## 5. Parameter mapping

- Gain: logarithmic control mapping to internal gain; calibrate range from reference.
- Mix: 0–100% internal clean/drive blend.
- Mid Freq: logarithmic 200 Hz–2.5 kHz.
- Bass/Treble: map to measured dB response, nominal ±15 dB target.
- Boost: 0–30 dB target, separate pre/post routing.
- Gate: calibrated threshold plus fixed or exposed timing only if reference behavior supports it.
- Output: dB mapping with smoothed gain.

Parameter smoothing: coefficient derived from sample rate and desired time constant; no block-rate zipper steps. Smooth routing changes with short crossfades to avoid clicks.

## 6. Required automated tests

- All parameters at min/mid/max; no NaN/Inf.
- 10-second silence; no DC drift, denormal CPU spike or gate chatter.
- Impulse and swept sine; stable EQ and latency.
- Mono input, stereo input with different L/R signals, mono-to-stereo and stereo-to-stereo.
- Mix 0/50/100; check latency/phase alignment.
- Boost pre/post; no unexpected clipping or discontinuity.
- Gate on/off with sustained notes and decaying tails.
- Sample rates 44.1/48/88.2/96/192 kHz and block sizes including 1, 16, 64, 512, 2048.
- Save/restore all parameters and automate them during playback.

## 7. Gate algorithm starting point

Use a linked stereo detector unless measurements demonstrate independent channels:
- envelope = smoothed absolute value or RMS;
- threshold in dBFS;
- separate open/close thresholds (hysteresis);
- attack and release smoothing;
- hold timer measured in samples;
- gain floor configurable internally;
- apply gain with a smoothed multiplier.

Do not use a hard instantaneous mute. Validate release against low guitar notes and reverb-like tails.

## 8. Implementation gates

**Gate A — model correctness:** exact control inventory and routing match documentation.  
**Gate B — numerical safety:** automated tests above pass.  
**Gate C — reference matching:** compare level-matched hardware captures.  
**Gate D — plugin integration:** only after separate DSP tests pass; preserve existing JUCE/APVTS state compatibility and plugin build pipeline.

## 9. Inputs required to advance beyond a functional approximation

A clean DI recording through the pedal at known input level, plus dry reference and control settings. For true circuit reconstruction, clear PCB photos of both sides and exact component markings are required. Without those, this document remains a functional design blueprint, not a component-accurate schematic.

# Independent reconstruction specification — Empress Effects Drive

**Status:** architecture specification v0.1; not a recovered original schematic.  
**Evidence class:** manufacturer product page/manual + secondary control documentation.  
**Goal:** clean-room DSP model from public behavior and later measured reference captures.

## Evidence-backed behavior

Manufacturer material describes an all-analog signal path, 1 MΩ input, 100 Ω output, 20 Hz–22 kHz (-3 dB) response, 9 V center-negative supply and 250 mA current requirement. It describes pre-drive sweepable mid shaping, a clean/overdrive blend, active Bass/Treble shelves after the mix, footswitchable boost configurable pre/post clipping, an adaptive noise gate and a clipping meter. Sources:
- https://empresseffects.com/products/drive
- https://www.manualslib.com/manual/4548079/Empress-Effects-Drive.html
- https://store.miroc.co.jp/category/CAT20_3/1110076.html

Control ranges reported in manufacturer/distributor documentation:
- Gain: nominal 6 dB to 40 dB range.
- Mix: fully clean to fully overdriven.
- Bass / Midrange / Treble: up to ±15 dB.
- Mid Freq: 200 Hz–2.5 kHz.
- Boost: 0–30 dB; pre- or post-drive configurable.
- Gate: threshold control.
- Output: master level.

The product's own block diagram indicates metering, tone control, pre-OD gain, overdrive, midrange shaping, clean and overdriven paths, post-OD bass/treble, output boost and gate control. Exact circuit order should be checked against the manual diagram before implementation.

## Proposed clean-room DSP graph

```text
Input
  ├─> input conditioning / headroom
  ├─> pre-drive mid bell (frequency 200 Hz–2.5 kHz; gain range to be measured)
  ├─> optional PRE boost
  ├─> gain stage
  ├─> nonlinear overdrive stage (candidate asymmetric soft saturation)
  │     └─> clipping activity meter detector
  ├─> dry path delay/alignment ─────────┐
  └─> driven path ──────────────────────┤
                                       └─> Mix
                                            -> active Bass shelf (nominal pivot 200 Hz)
                                            -> active Treble shelf (nominal pivot 2 kHz)
                                            -> optional POST boost
                                            -> adaptive gate
                                            -> output level / safety limiter
                                            -> Output
```

This graph is an implementation hypothesis based on documented function, not a claim about the pedal's transistor/op-amp topology. If the official block diagram's gate position or boost routing differs, revise the graph to match it.

## DSP implementation decisions

1. **Pre-drive mid EQ:** use a stable, parameter-smoothed peaking biquad. Map the sweep logarithmically from 200 Hz to 2.5 kHz. The Q and maximum boost/cut curve are unknown; expose internal calibration constants and mark defaults as estimates until measured.
2. **Gain / saturation:** start with a gain-controlled, level-compensated asymmetric soft clipper with adjustable bias and a frequency-dependent pre-emphasis stage. Do not claim transistor-level fidelity. Fit drive curves from measured transfer data.
3. **Clean blend:** align dry and wet paths to the same latency; use a linear or equal-power mix only after checking how the reference pedal behaves. Preserve low-frequency fundamentals.
4. **Post EQ:** active low/high shelves, nominal pivots 200 Hz and 2 kHz, maximum ±15 dB. Measure slope/Q and interaction.
5. **Boost:** separate pre/post routing switch. Do not simply add +30 dB at the final output without headroom management; model it as a gain stage at the selected point and measure clipping.
6. **Adaptive gate:** envelope/noise-floor detector with hysteresis, attack/release smoothing and hold. Must preserve note tails. Threshold response and detector topology are unknown.
7. **Meter:** derive from overdrive-stage activity, not output peak. Calibrate needle mapping against actual clipping/drive behavior.
8. **Safety:** denormal protection, finite-value guards, smoothed parameters, stereo-linked or dual-mono gate behavior validated against reference, no DC accumulation, bounded output.

## Required measurements before claiming a close emulation

- DI captures at multiple input levels (e.g. low, nominal and hot) across Gain/Mix positions.
- Frequency sweeps with pre-drive Mid Freq at 200 Hz, midpoint and 2.5 kHz; EQ at neutral and ± settings.
- Transfer curves: low-frequency sine and 1 kHz sine level sweeps; record harmonic spectrum and compression.
- Clean/wet blend alignment and phase at Mix 0/50/100%.
- Boost pre vs post at matched loudness.
- Gate opening/closing thresholds, release tail and playing-dynamics response.
- Input/output impedance and bypass response if hardware can be measured.

## Known unknowns

No verified original Drive PCB photos, component markings or complete component-level schematic are included. A reported Mid Freq potentiometer production issue is a reliability/repair note, not a behavior to emulate. Do not substitute Empress ZOIA or Bass Compressor boards.

## Acceptance criteria

A first DSP prototype may be called **functional approximation** only after all controls and routing work. It may be called **reference-matched** only after repeatable, level-matched captures show bounded error across the measurement set. It must never be labelled a 1:1 circuit clone without corresponding evidence.

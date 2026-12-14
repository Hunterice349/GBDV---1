# Independent reconstruction specification — Strymon BigSky MX

**Status:** functional architecture specification v0.1; not an original algorithm or schematic.  
**Evidence class:** Strymon official support and Rev B user manual.  
**Goal:** independent stereo reverb system with dual-engine routing and IR convolution; no reuse of original firmware or proprietary IRs.

## Manufacturer-confirmed system features

Official documentation states:
- 12 reverb types.
- Single or dual reverb operation per preset.
- Dual routing: Reverb 2 Off, Parallel, Series 1→2, Series 2→1, Split L/R and Split R/L.
- Stereo input/output.
- Impulse Response reverb with import of mono/stereo WAV IRs at 16/24-bit, 48 kHz; imported files are conformed to stereo 24-bit 48 kHz.
- Analog dry path with zero-latency dry signal.
- High-impedance discrete Class A JFET inputs.
- 800 MHz tri-core ARM processor and 32-bit floating-point processing.
- True relay bypass or selectable buffered bypass.
Sources:
- https://www.strymon.net/support/bigsky-mx/
- https://www.strymon.net/manuals/BigSky_MX_UserManual_RevB.pdf
- https://www.strymon.net/faq/how-do-bigskymxs-dual-algorithms-work/

Most algorithms create a wet copy of stereo input, sum that copy to mono, then apply stereo widening/processing; the original dry stereo path passes unaffected. The newer MX Room/Hall/Plate, Chamber and Impulse algorithms process left/right inputs separately without summing, according to Strymon support. This distinction must be represented explicitly.

## Independent engine architecture

```text
Stereo Input L/R
  ├─> dry stereo path (unaltered, latency aligned)
  ├─> Reverb Engine 1 input router
  │     └─> algorithm (mono-summed legacy-style OR true stereo, per engine model)
  └─> Reverb Engine 2 input router
        └─> algorithm (independent type/parameters)
              |
       Dual routing matrix:
       RV2 OFF / PARALLEL / SERIES 1->2 / SERIES 2->1 / SPLIT L|R / SPLIT R|L
              |
       Wet pan / width / level
              |
       Dry + Wet summing -> headroom control -> stereo output
```

This is a clean-room architecture based on documented routing behavior. It does not claim to reproduce Strymon's proprietary algorithms.

## Dual routing semantics

- **RV2 OFF:** engine 1 only.
- **PARALLEL:** both engines receive the source independently; outputs sum with independent pan.
- **SERIES 1→2:** input -> engine 1 -> engine 2.
- **SERIES 2→1:** input -> engine 2 -> engine 1.
- **SPLIT L|R:** engines receive source in parallel; engine 1 wet to left only, engine 2 wet to right only.
- **SPLIT R|L:** reverse split assignment.

Dry signal must remain stereo and separate from the wet routing matrix. Avoid accidental dry summing or mono collapse in split/series modes.

## Engine family plan

Implement independent generic algorithms, not reverse-engineered proprietary code:
1. Room — early reflections + short diffuse tail.
2. Hall — dense long-tail feedback-delay network (FDN).
3. Plate — dense metallic/diffuse network with controllable damping.
4. Chamber — dense early/late response with configurable coloration.
5. Spring — dispersive delay network with resonant modes.
6. Shimmer — pitch-shifted feedback path, bounded feedback.
7. Cloud / Bloom / Chorale / Magneto / Nonlinear — staged approximations only; keep each explicitly labelled as an independent interpretation until reference captures exist.
8. Impulse — partitioned convolution with user-supplied/licensed IR files.

## IR import specification

- Accept mono/stereo WAV at 16/24-bit, 48 kHz as the external interchange format.
- Convert to internal floating-point representation; preserve stereo channel distinction.
- Normalize metadata/format consistently, but do not normalize IR amplitude by default because it changes the captured space's level. Offer optional user-controlled normalization.
- Use partitioned convolution for low CPU and predictable latency.
- Report convolution latency and provide a low-latency partition mode.
- Do not bundle copyrighted factory IRs from Strymon. Use original captures, licensed IRs or user-imported files only.

## Parameters and state model

Per engine: Type, Mix, Decay, Pre-delay, Tone/damping, Modulation, Low End, Feedback, Voice/character, Pan, Freeze/Infinite, and algorithm-specific controls. Exact names/ranges/defaults must be aligned with the manual and later reference measurements. Per preset: engine 1/2 configurations, routing mode, bypass/spillover state and stereo settings.

Global: stereo/mono input configuration, input level/headroom, bypass mode, expression/MIDI mappings and preset management. Proprietary preset file compatibility is not a goal.

## Validation plan

- Stereo impulse and decorrelated-noise tests to identify mono-summed vs true-stereo response.
- Verify dry path sample alignment and unchanged stereo image.
- Test all six dual routing states with distinct test impulses on L/R.
- Measure decay envelopes, pre-delay, modulation rate/depth, damping and feedback stability.
- Test IR import, mono-to-stereo handling, stereo IR channel separation and convolution latency.
- Stress-test long decay and freeze/infinite states for denormals, NaN/Inf, runaway feedback and CPU spikes.
- Loudness-match all comparisons and preserve source/reference provenance.

## Known unknowns and restrictions

No BigSky MX PCB photographs, exact component markings or complete circuit schematic are included. The proprietary algorithms are not publicly specified at a level that permits exact reproduction. Original BigSky hardware/documentation is not evidence for BigSky MX internals. Use independent algorithms and original/licensed IRs; do not copy firmware, factory IRs or protected preset content.

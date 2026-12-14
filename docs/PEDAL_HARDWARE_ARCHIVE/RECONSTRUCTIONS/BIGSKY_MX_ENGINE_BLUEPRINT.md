# BigSky MX — independent dual-reverb engine blueprint

**Revision:** 0.1  
**Status:** DSP architecture proposal based on published user-visible routing and format requirements; not Strymon firmware or algorithm reconstruction.

## 1. Engine interface

Each engine is an independent stereo processor:

```cpp
struct ReverbEngineParameters {
    ReverbType type;
    float decaySeconds;
    float preDelayMs;
    float mix;
    float lowDampHz;
    float highDampHz;
    float modulationRateHz;
    float modulationDepth;
    float width;
    float freeze;
};
```

The actual plugin implementation should use its existing parameter/state conventions rather than copying this illustrative struct verbatim.

Engine contract:
- process stereo input and stereo wet output;
- support sample-rate preparation and reset;
- report latency;
- remain finite for all parameter combinations;
- avoid unbounded feedback;
- provide deterministic reset behavior;
- expose algorithm-specific parameters without changing shared parameter meaning.

## 2. Core algorithm families

### Room / Hall
Use a feedback delay network (FDN) with a stable orthogonal mixing matrix, per-line damping filters and delay lengths selected to reduce coincident modes. Room uses shorter delays and stronger early-reflection definition; Hall uses longer/d denser decay. Tune decay from measured RT60, not a knob label alone.

### Plate
Use a dense allpass/delay network with frequency-dependent damping and controllable diffusion. Avoid simply using a Hall network with a different preset name.

### Chamber
Combine early reflections and a dense late network. Allow controlled spectral coloration and shorter/medium decay.

### Spring
Use dispersive allpass sections and resonant modes. This is a behavioral spring model, not a physical mechanical simulation.

### Shimmer
Add pitch-shifted feedback paths with bounded feedback and anti-aliasing. Freeze must not permit numerical runaway.

### Impulse
Use partitioned convolution. Keep dry path separate; preserve stereo IR channels and provide explicit latency reporting.

Other branded algorithm names should remain independent interpretations until measured reference captures exist.

## 3. Dual-engine routing matrix

Let input be X=(L,R), engine outputs E1=(L1,R1), E2=(L2,R2).

- OFF: W=E1.
- PARALLEL: W=E1 + E2.
- SERIES 1→2: W=E2(E1(X)).
- SERIES 2→1: W=E1(E2(X)).
- SPLIT L|R: W=(left(E1(X)), right(E2(X))).
- SPLIT R|L: W=(left(E2(X)), right(E1(X))).

The split mapping must be explicit and tested with left-only and right-only impulses. Dry signal remains separate and stereo. Define wet gain compensation for parallel mode to avoid unexpected +6 dB summing.

## 4. Dry/wet and latency

- Keep dry stereo path independent of reverb engines.
- For convolution or oversampled processing, delay dry path to align wet only if the product design intends phase-coherent mixing; otherwise document the latency behavior and preserve the specified analog-dry concept.
- Host/plugin mode must report latency accurately.
- Use crossfades when switching routing or engine type to prevent clicks.
- The hardware's analog dry path cannot be literally duplicated in a fully digital plugin; a plugin can preserve a zero-delay or latency-compensated dry path as an approximation.

## 5. IR ingestion pipeline

1. Decode WAV PCM 16/24-bit and convert to float.
2. Require or resample to 48 kHz according to the import policy.
3. Mono IR: define explicit mono-to-stereo policy (dual mono or decorrelated widening; default should be dual mono to avoid inventing spatial information).
4. Stereo IR: preserve L/R impulse responses independently.
5. Validate duration, peak, DC, silence, malformed headers and non-finite samples.
6. Optional user-selected normalization; default preserve source amplitude.
7. Partition and precompute FFT data off the audio thread.
8. Atomically swap prepared IR data without allocation in processBlock.
9. Provide clear errors for unsupported files and resource limits.

Never bundle factory IR files without an explicit license. Include only original, user-provided or appropriately licensed IRs.

## 6. Stability and CPU strategy

- Preallocate FDN buffers in prepareToPlay.
- No heap allocation, file I/O, locks or FFT plan creation on audio thread.
- Bound feedback below unity with frequency-dependent damping.
- Smooth decay, damping, modulation and mix parameters.
- Flush or guard denormals.
- Check every stage for finite values in debug/test builds.
- Add CPU benchmarks for two active engines and long decay.
- Stress test 44.1–192 kHz and variable block sizes.

## 7. Validation matrix

| Test | Expected property |
|---|---|
| Left impulse only | channel routing and stereo image known |
| Right impulse only | no accidental channel swap |
| Decorrelated stereo noise | true-stereo preservation |
| Mono impulse | predictable stereo output |
| Parallel two-engine | bounded summing/headroom |
| Both series orders | distinct, repeatable output |
| Split L/R and R/L | exact side assignment |
| Long decay / freeze | no runaway or NaN |
| IR mono/stereo import | documented channel policy |
| Preset reload | exact engine/routing restore |

## 8. Implementation order

1. Stereo test harness and routing matrix.
2. One stable Room FDN engine.
3. Second independent engine and all six routing modes.
4. Plate/Hall/Chamber/Spring family.
5. Freeze and modulation.
6. IR loader and partitioned convolution.
7. UI/preset integration only after DSP tests pass.

## 9. Reference evidence still needed

For each algorithm, capture a dry impulse and wet output at several decay, tone, modulation and mix settings. For dual routing, record every mode with unique impulses on L/R. This is required to calibrate the clean-room engine; no proprietary algorithm is claimed.

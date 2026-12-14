# Empress Drive prototype — test report v0.4

## Scope

Standalone research module only. It is not included in the JUCE plugin target and is not connected to APVTS, GUI, presets or the production effect registry.

## Changes in this pass

- Increased the 2x oversampling decimator from 33 to 65 Blackman-windowed FIR taps.
- Updated FIR group delay and dry/clean alignment from 8 to 16 host samples.
- Updated the MIX=0 latency regression test to verify the 16-sample alignment.

## FIR response calculation

The 65-tap coefficient set was evaluated numerically at the 96 kHz oversampled rate. Results are relative magnitude in dB:

| Frequency | Magnitude |
|---:|---:|
| 5 kHz | 0.00 dB |
| 10 kHz | 0.00 dB |
| 15 kHz | 0.00 dB |
| 18 kHz | 0.00 dB |
| 20 kHz | -0.00 dB |
| 22 kHz | -0.66 dB |
| 24 kHz | -6.02 dB |
| 26 kHz | -22.71 dB |
| 28 kHz | -69.22 dB |
| 30 kHz | -75.27 dB |
| 36 kHz | -89.52 dB |

The longer filter materially improves passband flatness and stopband rejection compared with the previous 33-tap design. The transition region around 22–26 kHz remains a compromise; this is a 2x oversampling filter, not a brick-wall filter.

The FIR is linear phase. With 65 taps at 2x rate, group delay is 32 high-rate samples, equal to 16 samples at the host rate.

## Automated checks

GitHub Actions run \`49228179346\` on commit \`7b13e5929d814ea1d8fd0dd7f8d31b8f132b1190\`:
- GCC optimized compile and regression suite: passed.
- GCC UndefinedBehaviorSanitizer compile and suite: passed.
- Clang optimized compile and regression suite: passed.

Run URL: https://github.com/Hunterice349/GBDV---1/actions/runs/49228179346

## Existing spectral regression

At 48 kHz, 7 kHz sine, high drive, the folded 1 kHz component was previously measured 0.169067 in the naive single-rate reference and 0.009748 in the 2x oversampled path (approximately 94.2% lower for that test). The 16-case fifth-harmonic regression matrix also passed on the prior 33-tap version. The matrix is rerun on this 65-tap version by the Actions run above.

## Other covered cases

- MIX=0 remains dry with the documented 16-sample latency.
- Drive and Mid EQ controls change the signal.
- Stereo channels remain independent.
- NaN/Inf input and invalid parameter values do not escape as non-finite output.
- High drive, pre-boost and gate remain finite at 44.1, 48, 88.2, 96 and 192 kHz.
- Null pointers and zero-length blocks are guarded.

## Not yet verified

- No Empress hardware reference captures were available.
- CPU cost has not been benchmarked.
- EQ curves and gate envelope are not calibrated against a physical pedal.
- Parameter automation stress and click measurements remain outstanding.
- The prototype remains isolated from the shipping plugin.

## Next highest-priority work

1. Benchmark CPU at realistic block sizes and mono/stereo operation.
2. Stress parameter automation and measure discontinuities.
3. Calibrate nonlinear transfer, EQ and gate using level-matched hardware DI captures.
4. Only after these pass, review a separate plugin integration plan.

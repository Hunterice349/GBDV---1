# Empress Drive prototype — test report v0.5

## Scope

Standalone research module only. It is not included in the JUCE plugin target and is not connected to APVTS, GUI, presets or the production effect registry.

## Changes in this pass

- Increased the 2x oversampling decimator to 65 Blackman-windowed FIR taps.
- Updated FIR group delay and dry/clean alignment to 16 host samples.
- Added a parameter-automation stress test.
- Added a standalone CPU benchmark covering mono/stereo at 44.1, 48, 96 and 192 kHz.
- Added benchmark execution to the isolated research workflow.

## FIR response calculation

The 65-tap coefficient set was evaluated numerically at the 96 kHz oversampled rate. Relative magnitude:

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

Linear-phase group delay is 32 high-rate samples, equal to 16 host samples. The transition region around 22–26 kHz remains a compromise.

## Latest GitHub Actions run

Run \`49228495466\` on commit \`7693678646fd2d71d5dc00cc1c79a693c6b10259\`:
- GCC optimized compile and regression suite: passed.
- GCC UndefinedBehaviorSanitizer compile and suite: passed.
- Clang optimized compile and regression suite: passed.
- CPU benchmark compiled and executed under both compilers.
- Parameter automation stress test: passed.

Run URL: https://github.com/Hunterice349/GBDV---1/actions/runs/49228495466

## CPU benchmark

256-sample blocks, percentage of one real-time audio stream on the GitHub-hosted runner:

| Sample rate | Mono | Stereo |
|---:|---:|---:|
| 44.1 kHz | 0.64% | 1.24% |
| 48 kHz | 0.69% | 1.31% |
| 96 kHz | 1.38% | 2.63% |
| 192 kHz | 2.76% | 5.24% |

These numbers are runner-specific and should not be treated as performance guarantees for the user's computer.

## Parameter automation test

Drive and Mid EQ alternate every 64 samples after an eight-block warm-up, with constant input. Maximum adjacent-sample output change was 0.00304312. The test passed its 0.08 limit and verified finite output throughout. This is a regression test, not a complete perceptual click/noise assessment.

## Other covered cases

- MIX=0 remains dry with the documented 16-sample latency.
- Drive and Mid EQ controls change the signal.
- Stereo channels remain independent.
- NaN/Inf input and invalid parameter values do not escape as non-finite output.
- High drive, pre-boost and gate remain finite at 44.1, 48, 88.2, 96 and 192 kHz.
- Null pointers and zero-length blocks are guarded.
- Folded-harmonic regression matrix passes with the current 65-tap build.

## Not yet verified

- No Empress hardware reference captures were available.
- CPU measurements are from a GitHub-hosted runner, not the target PC or FL Studio.
- EQ curves and gate envelope are not calibrated against a physical pedal.
- Parameter automation stress needs broader patterns, block sizes and listening validation.
- The prototype remains isolated from the shipping plugin.

## Next highest-priority work

1. Correct gate release timing to a true time-constant mapping and add envelope regression tests.
2. Expand parameter automation and transient tests across block sizes.
3. Calibrate nonlinear transfer, EQ and gate using level-matched hardware DI captures.
4. Only after these pass, review a separate plugin integration plan.

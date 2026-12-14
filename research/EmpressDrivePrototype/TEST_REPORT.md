# Empress Drive prototype — test report v0.6

## Scope

Standalone research module only. It is not included in the JUCE plugin target and is not connected to APVTS, GUI, presets or the production effect registry.

## Changes in this pass

- Gate release now uses the correct exponential time-constant mapping: \`alpha = 1 - exp(-1 / (tau * sampleRate))\`.
- The detector envelope has a separate fixed 10 ms release, while the user control determines the gate gain's release time.
- Added a regression test for a 120 ms gate release after a loud-to-quiet signal transition.
- Kept the 65-tap 2x oversampling FIR and 16-host-sample latency.

## Latest GitHub Actions run

Run \`49228746084\` on commit \`e2d44f796e6a98261ab4d5ec222b21eddd0649c9\`:
- GCC optimized compile and regression suite: passed.
- GCC UndefinedBehaviorSanitizer compile and suite: passed.
- Clang optimized compile and regression suite: passed.
- CPU benchmark compiled and executed under both compilers.
- Parameter automation stress: passed.
- Gate release time-constant regression: passed.

Run URL: https://github.com/Hunterice349/GBDV---1/actions/runs/49228746084

## FIR response calculation

65-tap Blackman-windowed FIR at 96 kHz oversampled rate:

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

Linear-phase group delay is 32 high-rate samples, equal to 16 host samples.

## CPU benchmark

256-sample blocks, approximate percentage of one real-time audio stream on the GitHub-hosted runner:

| Sample rate | Mono | Stereo |
|---:|---:|---:|
| 44.1 kHz | 0.64% | 1.24% |
| 48 kHz | 0.69% | 1.31% |
| 96 kHz | 1.38% | 2.63% |
| 192 kHz | 2.76% | 5.24% |

These numbers are runner-specific, not target-PC performance guarantees.

## Parameter automation

Drive and Mid EQ alternate every 64 samples after warm-up, with constant input. Maximum adjacent-sample output change: 0.00304312. Regression limit: 0.08. The test passed; broader automation patterns and listening tests remain necessary.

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
- CPU measurements are from a GitHub-hosted runner, not FL Studio or the target PC.
- EQ curves and nonlinear transfer are not calibrated against a physical pedal.
- Parameter automation stress needs broader patterns, block sizes and listening validation.
- The prototype remains isolated from the shipping plugin.

## Next highest-priority work

1. Add broader transient, gate and automation regression tests at multiple block sizes.
2. Calibrate nonlinear transfer, EQ and gate using level-matched hardware DI captures.
3. Review latency reporting and host behavior in a dedicated JUCE integration branch only after the standalone model is approved.

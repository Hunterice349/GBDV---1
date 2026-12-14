# Empress Drive prototype — test report v0.8

## Scope

Standalone research module only. It is not included in the JUCE plugin target and is not connected to APVTS, GUI, presets or the production effect registry.

## Changes in this pass

- Added block-partition invariance tests at block sizes 1, 7, 16, 31, 64, 127, 256, 511 and 1024 samples.
- Added repeated Drive, Mid gain and Mid frequency automation tests at 16, 64, 127, 256 and 512 sample blocks.
- Corrected the README's FIR latency statement: 65 taps at 2x rate produce 16 host samples of group delay.
- Fixed the partition-test harness to advance the input pointer for each block.
- Warmed up the DSP before measuring automation discontinuities so startup latency and filter settling are not counted as automation clicks.
- No production plugin files, CMake files or production workflows changed.

## Latest GitHub Actions validation

Run \`49229355414\` on commit \`1ceedfd7893a2926ecf023468fba9a3efb51bfe7\`:
- GCC optimized compile and full regression suite: passed.
- GCC UndefinedBehaviorSanitizer compile and suite: passed.
- Clang optimized compile and full regression suite: passed.
- CPU benchmark compiled and executed under both compilers.
- Block-partition invariance: passed for all nine block sizes.
- Parameter automation stress: passed for all five block sizes.
- Gate release time-constant regression: passed.

Run URL: https://github.com/Hunterice349/GBDV---1/actions/runs/49229355414

## Current FIR design

65-tap Blackman-windowed FIR at 96 kHz oversampled rate. Linear-phase group delay is 32 high-rate samples, equal to 16 host samples. The dry and clean paths use the same reported host latency.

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

## Test coverage

- MIX=0 dry-path alignment and reported 16-sample latency.
- Drive and Mid EQ response.
- Independent stereo channels.
- Finite output for NaN/Inf input and invalid parameter values.
- High drive, pre-boost and gate at 44.1, 48, 88.2, 96 and 192 kHz.
- Folded-harmonic regression sweep: 5, 7, 9 and 11 kHz with four Drive settings.
- Gate 120 ms release after loud-to-quiet transition.
- Host block partition invariance across nine block sizes.
- Parameter automation across five block sizes.

## Performance baseline

Prior GitHub-hosted runner benchmark, 256-sample blocks:

| Sample rate | Mono | Stereo |
|---:|---:|---:|
| 44.1 kHz | 0.64% | 1.24% |
| 48 kHz | 0.69% | 1.31% |
| 96 kHz | 1.38% | 2.63% |
| 192 kHz | 2.76% | 5.24% |

These are runner-specific figures, not target-PC guarantees.

## Remaining limitations

- No physical Empress Drive reference captures are available; 1:1 sound matching is not established.
- The FIR response table is a numerical design calculation; a full swept response and phase plot still need independent reproducible verification.
- CPU performance must be measured on the target host and in the plugin context.
- Parameter automation regression does not replace listening tests.
- This remains an isolated prototype, not an integrated plugin effect.

## Next priority

1. Independently measure FIR passband, stopband and phase/group delay with a reproducible frequency sweep.
2. Run an expanded aliasing sweep across more input levels and frequencies.
3. Calibrate nonlinear transfer, EQ and gate using level-matched hardware DI captures.
4. Only then review a separate JUCE integration plan.

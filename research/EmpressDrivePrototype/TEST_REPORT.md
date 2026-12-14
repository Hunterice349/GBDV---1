# Empress Drive prototype — test report v0.7

## Scope

Standalone research module only. It is not included in the JUCE plugin target and is not connected to APVTS, GUI, presets or the production effect registry.

## Changes in this pass

- Added block-partition invariance tests at block sizes 1, 7, 16, 31, 64, 127, 256, 511 and 1024 samples.
- Added repeated Drive, Mid gain and Mid frequency automation tests at 16, 64, 127, 256 and 512 sample blocks.
- Corrected the README's FIR latency statement: 65 taps at 2x rate produce 16 host samples of group delay.
- No production plugin files, CMake files or production workflows changed.

## Previous validation baseline

GitHub Actions run \`49228746084\` passed GCC optimized, GCC UBSan and Clang optimized test suites, CPU benchmark and the gate time-constant regression:
https://github.com/Hunterice349/GBDV---1/actions/runs/49228746084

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

1. Run the new block-size and automation tests in GCC, Clang and UBSan.
2. If green, independently measure the FIR response and alias behavior with a reproducible sweep.
3. Only then proceed to hardware capture calibration and a separate JUCE integration review.

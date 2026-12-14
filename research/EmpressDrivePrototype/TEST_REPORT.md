# Empress Drive prototype — test report v0.9

## Scope and isolation

Standalone research module only. It is not included in the JUCE plugin target and is not connected to APVTS, GUI, presets or the production effect registry. Production source, CMake files and production workflows remain untouched.

## Latest GitHub Actions validation

Run \`49229900526\` on commit \`5d4b5c63cdef6006975926861d9baea8bc40dbef\`:
- GCC optimized DSP suite: passed.
- GCC UndefinedBehaviorSanitizer suite: passed.
- Clang optimized DSP suite: passed.
- FIR analyzer compiled and passed under GCC and Clang.
- CPU benchmark compiled and executed under both compilers.
- Block-partition and parameter-automation regressions passed.

Run URL: https://github.com/Hunterice349/GBDV---1/actions/runs/49229900526

## FIR frequency and phase measurement

A new standalone analyzer independently reconstructs the coefficient-generation equation used by the DSP and evaluates its complex response at 10 Hz increments at 96 kHz high-rate sample rate.

| Measurement | Result |
|---|---:|
| DC gain | 1.000000 |
| Coefficient symmetry max error | 0.000000 |
| Passband min, 0–20 kHz | -0.003078 dB |
| Passband max, 0–20 kHz | +0.001424 dB |
| Passband peak-to-peak ripple | 0.004503 dB |
| Worst response, 26–48 kHz | -22.705268 dB at 26 kHz |
| Response at 28 kHz | -69.221713 dB |
| Response at 44 kHz | -105.523390 dB |
| Theoretical group delay | 32 high-rate = 16 host samples |
| Numerical group-delay max error, 100 Hz–20 kHz | 0.000000 high-rate samples |

Selected response points:

| Frequency | Magnitude |
|---:|---:|
| 5 kHz | -0.000117 dB |
| 10 kHz | -0.000185 dB |
| 15 kHz | +0.000547 dB |
| 18 kHz | +0.001424 dB |
| 20 kHz | -0.003078 dB |
| 22 kHz | -0.660715 dB |
| 24 kHz | -6.020673 dB |
| 26 kHz | -22.705268 dB |
| 28 kHz | -69.221713 dB |
| 30 kHz | -75.266785 dB |
| 36 kHz | -89.519067 dB |
| 40 kHz | -103.191140 dB |
| 44 kHz | -105.523390 dB |

The 22–26 kHz region is the transition band. The passband ripple is very low. Stopband attenuation is frequency-dependent: the worst point at the beginning of the specified stopband is about -22.7 dB, improving rapidly above 28 kHz.

Important limitation: this is the decimator FIR's linear response. It is not a complete measurement of the combined interpolation, nonlinear waveshaper and decimation chain, nor a universal alias-rejection guarantee.

## DSP regression coverage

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

Runner-specific figures, not target-PC guarantees.

## Remaining limitations and next work

1. Measure the complete interpolation + waveshaper + decimator alias response over a denser input-frequency and drive matrix.
2. Consider whether the -22.7 dB worst point at 26 kHz is sufficient for the intended transition region or whether a longer FIR is justified by measured alias reduction versus CPU cost.
3. Validate with level-matched hardware DI captures. No physical reference captures are currently available; 1:1 Empress matching is not established.
4. Benchmark on the target host and in the plugin context before integration.

No production plugin integration is authorized or performed in this research step.

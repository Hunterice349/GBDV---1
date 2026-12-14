# Empress Drive clean-room DSP prototype (isolated)

This module is independent of JUCE, the shipping plugin, APVTS, GUI, CMake targets and CI workflows. Compile and run manually:

~~~sh
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic EmpressDriveDSP.cpp EmpressDriveDSPTests.cpp -o empress_drive_tests
./empress_drive_tests
~~~

## Implemented in v0.2
- Separate classic host dry/wet \`mix\` and internal clean/drive \`cleanBlend\`.
- Pre-drive sweepable mid band, 200 Hz–2.5 kHz.
- 2x oversampled asymmetric soft-clipping stage with a 65-tap Blackman-windowed FIR decimator.
- FIR group delay is 16 host samples; \`latencySamples()\` reports this and dry/clean paths are delayed to align.
- Bass and treble post-shaping, pre/post boost routing, output gain.
- Envelope gate with attack/release smoothing.
- Parameter ramps, mono/stereo independent state, finite-value guards and bounded output.

## Automated validation

The isolated GitHub Actions workflow `.github/workflows/empress-research.yml` compiles and runs the standalone tests with GCC and Clang; GCC also runs UndefinedBehaviorSanitizer. This workflow does not build or modify the shipping plugin.

## Current verification
- C++20 optimized build with \`-Wall -Wextra -Wpedantic\`: passed.
- Runtime regression suite: passed.
- UndefinedBehaviorSanitizer build and run: passed.
- Spectral regression at 48 kHz, 7 kHz sine, high drive: folded 1 kHz component measured 0.169067 in naive reference and 0.009748 in the 2x oversampled path (ratio 0.0577; approximately 94.2% lower for this test case).
- AddressSanitizer runtime could not execute in the current container because its shadow-memory reservation failed; this is an environment limitation, not a passing ASan result.

## Latest automated benchmark (GitHub-hosted runner)

With 256-sample blocks, measured approximate CPU time as a percentage of one real-time audio core: 48 kHz mono 0.69%, 48 kHz stereo 1.31%, 96 kHz stereo 2.63%, and 192 kHz stereo 5.24%. These are runner-specific measurements, not guaranteed target-PC figures. Regression coverage now includes repeated Drive/Mid EQ automation at block sizes 16, 64, 127, 256 and 512 samples, plus output invariance across host block partitions.

## Expanded regression tests

The latest test pass checks output invariance when the same audio is processed in blocks of 1, 7, 16, 31, 64, 127, 256, 511 and 1024 samples. It also stresses Drive, Mid gain and Mid frequency automation at 16, 64, 127, 256 and 512 sample block sizes. Startup transients are excluded from the automation discontinuity metric.

## Independent FIR response measurement

The standalone analyzer in \`EmpressDriveFIRAnalysis.cpp\` reproduces the 65-tap coefficient design and measures the complex frequency response at 10 Hz increments. It runs in both GCC and Clang CI jobs.

- High-rate design sample rate: 96 kHz.
- Passband (0–20 kHz): -0.003078 to +0.001424 dB.
- Passband peak-to-peak ripple: 0.004503 dB.
- Worst response from 26–48 kHz: -22.705 dB at 26 kHz; attenuation reaches -69.222 dB at 28 kHz and -105.523 dB at 44 kHz.
- Symmetric coefficients produce exactly 32 high-rate samples of group delay, or 16 host samples. Numerical phase-slope check from 100 Hz to 20 kHz agrees within the printed precision.

The 22–26 kHz region is the transition band, not the flat passband. The reported FIR response is the decimator's linear frequency response; it does not by itself characterize the full interpolation + nonlinear waveshaper + decimation alias rejection.

## Gate timing refinement

The gate release control now maps milliseconds to a true exponential time constant. The detector envelope uses a separate 10 ms release so the user-selected release controls the gain recovery rather than slowing both detector and gain stage together. A 120 ms regression test verifies gradual closure after a loud-to-quiet transition.

## Limitations
This is a functional approximation, not an Empress schematic or 1:1 model. The oversampling result is a single controlled regression, not proof of universal alias rejection. The FIR response is measured by a standalone numerical sweep in CI; the complete interpolation-plus-decimation alias response still requires wider input-frequency/drive sweeps. EQ shapes and gate behavior still require level-matched reference captures. No factory component values are claimed.

## Integration policy
The module has not been integrated into the plugin. Before integration, review host latency reporting, measure frequency/phase response, benchmark CPU, test parameter automation and run a broader aliasing sweep. Existing plugin source, GUI, CMake and CI files are not changed.

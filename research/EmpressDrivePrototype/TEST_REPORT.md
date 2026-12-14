# Empress Drive prototype — test report v0.2

## Scope

Standalone research module only:
- \`EmpressDriveDSP.h\`
- \`EmpressDriveDSP.cpp\`
- \`EmpressDriveDSPTests.cpp\`

The module is not included in the JUCE plugin target and is not connected to APVTS, GUI, presets or the production effect registry.

## Changes in this pass

- Added 2x waveshaper oversampling using midpoint/current interpolation.
- Added a 33-tap Blackman-windowed FIR low-pass decimator.
- Added explicit 8-sample processing latency.
- Delayed the host dry path and internal clean path by the same amount to keep MIX and clean-blend paths aligned.
- Added a regression test for folded harmonic energy at a known alias frequency.

## Executed local checks

Optimized build and run:

~~~sh
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic EmpressDriveDSP.cpp EmpressDriveDSPTests.cpp -o empress_drive_tests
./empress_drive_tests
~~~

Result: \`EmpressDriveDSP prototype tests passed.\`

UndefinedBehaviorSanitizer:

~~~sh
g++ -std=c++20 -O1 -g -fsanitize=undefined -fno-omit-frame-pointer -Wall -Wextra -Wpedantic EmpressDriveDSP.cpp EmpressDriveDSPTests.cpp -o empress_drive_tests_ubsan
./empress_drive_tests_ubsan
~~~

Result: \`EmpressDriveDSP prototype tests passed.\`

AddressSanitizer compilation succeeded, but runtime execution is unavailable in this container: ASan could not reserve its shadow-memory range. Do not interpret this as an ASan pass.

## Spectral regression result

Test: 48 kHz sample rate, 7 kHz sine input, high drive, measure folded component at 1 kHz. A naive single-rate tanh reference measured 0.169067; the oversampled path measured 0.009748. Ratio: 0.0577, approximately 94.2% lower in this specific test.

This result validates the regression case only; it is not a general aliasing specification or proof of hardware matching.

## Other covered cases

- Host MIX at 0% remains dry after the reported 8-sample latency.
- Drive control changes the nonlinear response.
- Mid EQ responds to frequency and gain changes.
- Stereo channels remain independent.
- NaN/Inf input and invalid parameter values do not escape as non-finite output.
- High drive, pre-boost and gate remain finite at 44.1, 48, 88.2, 96 and 192 kHz.
- Null pointers and zero-length blocks are guarded.

## Not yet verified

- No hardware reference captures were available, so no claim of sonic matching is made.
- The FIR/interpolation response needs a broader frequency and drive sweep.
- CPU cost has not been benchmarked.
- The 8-sample latency must be reported by the host if this module is ever integrated.
- The prototype has not been integrated into the plugin.

## Next highest-priority work

1. Run a broader alias-frequency/drive sweep and quantify stopband behavior.
2. Measure frequency and phase response, including the EQ sections.
3. Benchmark CPU and stress parameter automation.
4. Calibrate nonlinear transfer and boost routing with level-matched DI captures.
5. Only after those pass, review a separate integration plan.

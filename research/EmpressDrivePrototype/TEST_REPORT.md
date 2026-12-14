# Empress Drive prototype — test report v0.3

## Scope

Standalone research module only. It is not included in the JUCE plugin target and is not connected to APVTS, GUI, presets or the production effect registry.

## Changes in this pass

- Added 2x waveshaper oversampling using midpoint/current interpolation.
- Added a 33-tap Blackman-windowed FIR low-pass decimator.
- Added explicit 8-sample processing latency.
- Delayed host dry and internal clean paths by the same amount.
- Added spectral regression at a single folded 7th harmonic and a 16-case matrix for folded 5th-harmonic energy (four input frequencies × four drive settings).

## Executed local checks

Optimized build:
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

AddressSanitizer compilation succeeded, but runtime execution is unavailable in this container because ASan could not reserve its shadow-memory range. This is not an ASan pass.

## Spectral results

At 48 kHz, 7 kHz sine, high drive, the folded 1 kHz component measured 0.169067 in the naive single-rate reference and 0.009748 in the 2x oversampled path (ratio 0.0577; approximately 94.2% lower for this test).

A further 16-case matrix tested 5th-harmonic foldback at 5, 7, 9 and 11 kHz with 12, 24, 36 and 40 dB drive. All cases passed the regression requirement that the oversampled component be at least 25% lower than the naive reference. Diagnostic ratios ranged approximately from 0.004 to 0.402. The 3 kHz case was intentionally excluded because its 5th harmonic remains below the 24 kHz Nyquist limit and is not an alias.

These are controlled regression comparisons against a naive waveshaper, not a universal alias-rejection specification and not proof of hardware matching.

## Other covered cases

- MIX=0 remains dry with the documented 8-sample latency.
- Drive and Mid EQ controls change the signal.
- Stereo channels remain independent.
- NaN/Inf input and invalid parameter values do not escape as non-finite output.
- High drive, pre-boost and gate remain finite at 44.1, 48, 88.2, 96 and 192 kHz.
- Null pointers and zero-length blocks are guarded.

## Not yet verified

- No Empress hardware reference captures were available.
- Full frequency/phase response and EQ curves are not calibrated.
- CPU cost has not been benchmarked.
- The 8-sample latency must be reported by the host if integrated.
- The prototype remains isolated from the shipping plugin.

## Next highest-priority work

1. Measure the FIR passband/stopband and phase response.
2. Benchmark CPU and stress parameter automation.
3. Calibrate nonlinear transfer, EQ and gate using level-matched hardware DI captures.
4. Only after these pass, review a separate plugin integration plan.

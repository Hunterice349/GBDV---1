# Empress Drive prototype — test report v0.1

## Scope

Standalone research module only:
- \`EmpressDriveDSP.h\`
- \`EmpressDriveDSP.cpp\`
- \`EmpressDriveDSPTests.cpp\`

The module is not included in the JUCE plugin target and is not connected to APVTS, GUI, presets or the production effect registry.

## Executed local checks

The standalone test program was compiled with a C++20 compiler using warnings enabled and run successfully:

~~~sh
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic EmpressDriveDSP.cpp EmpressDriveDSPTests.cpp -o empress_drive_tests
./empress_drive_tests
~~~

Result: \`EmpressDriveDSP prototype tests passed.\`

The same test suite was also built and run with AddressSanitizer and UndefinedBehaviorSanitizer:

~~~sh
g++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Wpedantic EmpressDriveDSP.cpp EmpressDriveDSPTests.cpp -o empress_drive_tests_san
./empress_drive_tests_san
~~~

Result: \`EmpressDriveDSP prototype tests passed.\`

## Covered cases

- Host MIX at 0% remains dry after smoothing settles.
- Drive control changes the nonlinear response.
- Mid EQ responds to frequency and gain changes.
- Stereo channels remain independent.
- NaN/Inf input and invalid parameter values do not escape as non-finite output.
- High drive, pre-boost and gate remain finite at 44.1, 48, 88.2, 96 and 192 kHz.
- Null pointers and zero-length blocks are guarded.

## Not yet verified

- This is not a GitHub Actions run; the tests were run in the local development container.
- Aliasing performance is not yet measured. The current clipper is not oversampled.
- No hardware reference captures were available, so no claim of sonic matching is made.
- The prototype has not been integrated into the plugin and must not be used as a release-ready effect yet.

## Next highest-priority work

1. Add a band-limited oversampling stage and aliasing regression test.
2. Measure the EQ curves and gate envelope against a real Empress Drive.
3. Calibrate nonlinear transfer and boost routing with level-matched DI captures.
4. Only after those pass, review a separate integration plan.

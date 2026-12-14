# Empress Drive clean-room DSP prototype (isolated)

This module is independent of JUCE, the shipping plugin, APVTS, GUI, CMake targets and CI workflows. Compile and run manually:

~~~sh
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic EmpressDriveDSP.cpp EmpressDriveDSPTests.cpp -o empress_drive_tests
./empress_drive_tests
~~~

## Implemented in v0.1
- Separate classic host dry/wet \`mix\` and internal clean/drive \`cleanBlend\`.
- Pre-drive sweepable mid band, 200 Hz–2.5 kHz.
- Bounded asymmetric soft-clipping starting curve with adjustable internal bias.
- Bass and treble post-shaping, pre/post boost routing, output gain.
- Envelope gate with attack/release smoothing.
- Parameter ramps, mono/stereo independent state, finite-value guards and bounded output.

## Limitations
This is a functional approximation, not an Empress schematic or 1:1 model. The current clipper is not oversampled. Aliasing measurement and a properly band-limited oversampling stage are the next DSP refinement before plugin integration. EQ shapes and gate behavior still require level-matched reference captures. No factory component values are claimed.

## Integration policy
Do not add these files to the shipping plugin target until standalone tests, aliasing checks, reference comparisons and API review are complete. Existing plugin source, GUI, CMake and CI files are not changed.

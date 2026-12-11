# Fuzz pedal artwork

`Fuzz.png` is the embedded face artwork for the Fuzz pedal. CMake includes it
in the existing `GBDVArtistSkinAssets` JUCE BinaryData target, so the VST3
does not depend on a separately installed image or a user-data sidecar.

The artwork already contains the two physical control knobs, central jewel,
and metal footswitch. The pedal UI draws the artwork as its base and maps
interactive FUZZ and VOLUME hit areas and the footswitch to those photographed
controls. The Germanium / Silicon selector remains an interactive overlay.
The central jewel receives a smoothly animated red halo while the Fuzz slot
is enabled in the signal chain.

The legacy `fuzzTone` APVTS parameter remains available for older saved
sessions and automation, but is not presented as a third physical control.

The DSP is a lightweight sample-rate-aware two-stage transistor-style model
inspired by the Fuzz Face topology. It is an approximation, not a claim of
measured hardware equivalence.

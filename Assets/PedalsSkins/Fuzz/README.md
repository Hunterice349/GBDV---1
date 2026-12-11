# Fuzz pedal reference

`Fuzz.png` is a development reference only. It is intentionally not listed in
`CMakeLists.txt`, not passed to `juce_add_binary_data`, and not loaded by the
plugin at runtime.

The Fuzz pedal face is drawn procedurally with JUCE graphics. The visible
controls are FUZZ (transistor-stage saturation), VOLUME (output level), and
the footswitch (the existing Fuzz enable parameter).

The legacy `fuzzTone` APVTS parameter remains for older saved sessions and
automation, but is no longer shown as a third physical control.

The DSP is a lightweight sample-rate-aware two-stage transistor-style model
inspired by the Fuzz Face topology. It is an approximation, not a claim of
measured hardware equivalence.
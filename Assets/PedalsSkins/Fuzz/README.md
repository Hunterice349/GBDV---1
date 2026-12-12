# Fuzz Face pedal skin

The Fuzz Face uses the external image at `Fuzz.png` as its enclosure skin.
The image is fitted to the pedal-face bounds with its aspect ratio preserved
and clipped so it cannot cover neighbouring tiles or the pedalboard UI.

Live JUCE controls are drawn above the skin and remain connected to the
existing APVTS parameters: FUZZ and VOLUME rotate independently and control
the Fuzz DSP. The Germanium / Silicon selector remains a separate live control.
The image is an appearance asset only; it does not replace or alter DSP.

The Windows package validation expects this artwork at
`Assets/PedalsSkins/Fuzz/Fuzz.png`. Keep the file in the repository and in
the portable skin package.

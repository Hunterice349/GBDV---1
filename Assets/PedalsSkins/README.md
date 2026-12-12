# PedalsSkins — reference images for pedal emulations

This is the image drop-off area for the pedal models in GBDV-1. Add your original reference images to the matching folder below. Keep originals unchanged; do not resize or compress them before uploading.

## Pedal folders

- `Fuzz/` — existing Fuzz Face reference (keep its current files).
- `Drive/` — overdrive / drive pedal.
- `EQ/` — equalizer pedal.
- `Reverb/` — reverb pedal.
- `RingModulator/` — ring modulator pedal.
- `Delay/` — delay pedal.
- `Amp/` — amplifier / amp section reference.
- `Modulation/` — one multi-mode modulation pedal containing Chorus, Flanger, Phaser, Tremolo, Vibrato, Phase, Liquid, Auto-Wah, Slow Ring and Lo-Bit.

## Image upload

Put the main reference image in the matching folder. You can also add close-ups of labels, knobs, switches and alternate views. Keep clear filenames, for example `Pedal.png`, `Controls.png` and `SideView.png`.

## Important safety note

These folders are reference-image storage only. Adding images here does not modify source code, DSP, the embedded skin catalogue or the build. Integration will be a separate reviewed step after the image and control layout are identified. The current build pipeline embeds a separate legacy skin library from `assets/skins`; do not move or rename that library as part of this upload workflow.

The plugin's existing Fuzz files and stable branch are not to be replaced during this asset-preparation stage.

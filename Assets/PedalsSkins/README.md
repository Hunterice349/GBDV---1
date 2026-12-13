# GBDV-1 model-specific pedal skins

This directory is the source-of-truth for **32 distinct pedal models** from the supplied `Pedal Skins.rar` archive, plus the patch-cable accessory. The machine-readable source map is `pedal-catalogue.json`.

## UI contract

- The library chooser and pedalboard must resolve the **same pedal-model ID** and therefore show the same artwork, name, model controls and mode state.
- A pedal model is not the same thing as a DSP family. DD-8 and DD-200 are separate model identities using the delay family; TS9 and Tumnus are separate drive models; modes inside the pink AT-03 are one multi-mode Modulation pedal, not eleven duplicate pedals.
- Every pedal face uses its reference artwork clipped to a model-specific rounded 3D enclosure. JUCE draws live knobs, selectors, footswitch, LED glow, labels and shadows above the face image.
- The footswitch bypasses the selected pedal instance. Mode selectors change the DSP mode within that model; they do not add another pedal to the board.
- Preserve the current Fuzz artwork and all existing VST3/CI behavior while migrating other models.

## Model grouping decisions

- **Modulation / AT-03:** one pink multi-mode pedal with Chorus, Flanger, Phaser, Tremolo, Vibrato, Phase/Liquid, Auto-Wah, Stutter, Ring and Lo-Bit modes. The separate Moog MF-102 remains its own Ring Modulator pedal.
- **Boss SL-2:** remains a separate pattern slicer model. It is not merged into the AT-03's simple Tremolo mode.
- **Drive / Fuzz variants:** Empress Drive, TS9, Tumnus, Fuzz Face, Soul Food, Big Muff, Octavio and Metal Muff remain distinct model identities with their own faces and control maps.
- **Delay / Reverb variants:** DD-8/DD-200 and RV-6/RV-500/BigSky MX remain separate models, even when they share an underlying DSP family.
- **Non-guitar pedals:** ADSR, bass amp, vocal pitch, harmonizer, looper, freeze, synth, tuner and vocoder models are part of the requested catalogue too.

## Image and research source

The original 32 pedal PNGs and 32 research text files were visually inspected in the supplied archive. Their exact archive paths are listed in `pedal-catalogue.json`. The archive notes are AI-assisted and may contain approximate or incorrect hardware claims; treat uncertain circuit details and parameter ranges as provisional until checked against primary manuals/schematics.

At this stage, repository folders and model mapping are being prepared. Only the already-present `Drive/Drive.png` and `Fuzz/Fuzz.png` are currently stored here as model-face PNGs; the other archive images still need to be copied into their matching folders and embedded in the plugin. No DSP audit or claims of full model emulation are made in this preparation commit.

## Accessory

`PatchCable/` contains the reference for the short, low-profile shielded patch cable with right-angle 6.35 mm plugs. It is a visual board accessory, not an audio effect.

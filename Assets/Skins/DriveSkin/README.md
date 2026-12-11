# Drive Skin — asset drop folder

This folder is the first dedicated visual-asset package for the Overdrive pedal.
It is intentionally separate from the existing photo-skin artwork and does not change DSP, parameter IDs, automation, or the current pedalboard UI.

## Where to place files

- `Pedal/` — complete pedal renders, body artwork, and optional separate body layers.
- `Knobs/Drive/` — Drive control model/renders.
- `Knobs/Tone/` — Tone control model/renders.
- `Knobs/Level/` — Level control model/renders.
- `Switch/` — footswitch and its visual states.
- `Display/` — screen frame, screen background, and screen graphics.
- `Decorations/` — labels, badges, screws, trim, overlays, and other details.
- `References/` — reference images and design notes.

## Recommended delivery

For static transparent elements, use PNG with alpha. For opaque texture/photo layers, use JPG or PNG. Keep original editable 3D source files (for example, Blender files) in a clearly named `Source/` subfolder if you want to provide them.

For a rotary knob intended to rotate in the plugin, provide either:
1. a transparent sprite sheet with evenly spaced rotation frames, identical frame dimensions, and the knob centered in every frame; or
2. a single front-facing render plus the editable 3D source, so a consistent rotation set can be rendered later.

Please use descriptive filenames, for example:
- `drive_knob_sprite_64.png`
- `tone_knob_sprite_64.png`
- `level_knob_sprite_64.png`
- `footswitch_on.png`
- `footswitch_off.png`
- `display_frame.png`

## Important

- Do not rename or replace existing plugin parameters: the pedal currently uses Drive, Tone, and Level, plus the slot-level MIX and pedal SWITCH.
- The display must mirror the same parameter values as the main controls; it must not create duplicate independent parameters.
- Keep the pedal artwork visually consistent between the effect catalogue and the inserted pedal.
- No asset is considered integrated until it has been checked in the plugin at supported UI scales and in FL Studio.
- This is an asset staging area only. Existing artwork and working audio behavior remain untouched.

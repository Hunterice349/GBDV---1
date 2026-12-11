# PedalsSkins — pedal emulation assets

This is the single drop-off location for reference images and visual assets for individual guitar-pedal emulations.

## Workflow
- Add one pedal image at a time in its own named subfolder.
- Start with `Fuzz/`.
- Keep the original image unchanged. If you have multiple angles or details, add them to that pedal's folder with clear filenames.
- Do not upload plugin source code or replace existing plugin artwork here.

## Planned structure
- `Fuzz/` — first pedal to audit and emulate.
- Additional pedal folders will be added as each new pedal is selected.

## Important
A reference image is enough to begin a visual and control-layout audit. For accurate circuit-level sound emulation, the image may need to be supplemented later with the exact model name, circuit/schematic, manual, or sound references. We will not assume unknown controls or circuit details from the picture alone.

All work starts on the isolated `feature/drive-pedal-skin-assets` branch, based on the known working #407 baseline. Assets are staged first; DSP/UI integration is a separate, reviewed change. The stable branch and current working plugin are not changed by uploading a reference image.

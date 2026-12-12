# Pedal skin assets

This folder contains the eight supplied pedal-face artworks. These are source assets, not eight completed pedal implementations. The plugin embeds the optimized images into JUCE BinaryData during the CMake build; it must not depend on external image files after installation.

## Current asset inventory

| Folder | Source artwork | Intended effect family |
|---|---|---|
| `Amp/` | `AMP.png` | Amp / cabinet |
| `Delay/` | `Delay.png` | Delay |
| `Drive/` | `Drive.png` | Overdrive and hard clip |
| `EQ/` | `EQ.png` | Equalizer |
| `Fuzz/` | `Fuzz.png` | Fuzz |
| `Modulation/` | `Chorus Flanger Phaser Tremolo Vibra Phase Liquid Auto Wah Stutt Ring Low Bit.png` | Modulation family |
| `Reverb/` | `Reverb.png` | Reverb |
| `RingModulator/` | `Ring Modulator.png` | Ring modulation |

Keep the original artwork unchanged. If a replacement or alternate angle is supplied, preserve it as a separate, clearly named file until it has been reviewed.

## Integration status

- **Fuzz:** reference implementation for the photographed pedal face, live parameter controls, transistor-mode selector, physical footswitch overlay, and enabled-state jewel glow.
- **Other supplied artworks:** embedded by the build pipeline, but they must not be described as fully integrated just because the files exist. Their individual control positions, parameter mappings, and footswitch hit areas still need to be implemented and verified.
- **Reverb:** artwork is present, but the current pedalboard's 13-tile effect list does not yet expose a Reverb tile. Do not silently map Reverb artwork onto another effect.

## Safe implementation rules

1. Preserve the Fuzz implementation and its original image as the visual/interaction reference.
2. Use each artwork only for its matching effect family; do not delete unique source artwork as a supposed duplicate.
3. Do not guess control locations from an image. Confirm the face layout before adding hit regions.
4. Every visible knob, switch, and footswitch must read/write the correct APVTS parameter or exact chain-slot state.
5. Keep images embedded in the VST3 through the existing CMake optimizer and BinaryData target.
6. Verify Windows VST3 build, DSP tests, pluginval, and FL Studio loading after each integration stage.

The implementation work is isolated on `feature/pedal-skins-fuzz-parity`, based on the successful `feature/independent-pedal-instances` build. The stable branch is not changed.

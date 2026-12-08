# HUNTERICE RECORDS - GBDV-1

A compact, modular multi-effects audio processor by Hunterice Records.

## Current target

- Product and VST3 display name: **Hunterice Records - GBDV-1**.
- Windows x64 VST3, with FL Studio as the primary host-validation target.
- JUCE 8.0.6 and CMake.
- Audio FX only in the current product phase.
- Searchable effect catalogue and modular pedalboard architecture.
- Up to 12 simultaneously active FX modules as a design target.
- Genre/subculture pedalboards and visual-only skins.
- Compact core binary target of approximately 2 MB; optional large resources are separate.

## Functional effects

Overdrive and Fuzz are implemented as independent DSP modules and are connected in the serial audio path. Both provide Drive, Tone, Level, Dry/Wet MIX and independent bypass controls. They have dedicated DSP test targets, and the user has confirmed both effects work in FL Studio and have distinct sound characters.

The effect catalogue also contains planned entries. Planned entries are metadata only and are not available DSP effects yet.

## Windows installation on another drive

The Windows build produces a separate **D-drive installer package**. It stores the actual VST3 bundle on the selected drive (default: D:\Hunterice Audio\VST3) and creates a symbolic link in Windows' standard VST3 directory on C:.

1. Download and extract the Hunterice-Records-GBDV-1-D-Drive-Installer Actions artifact.
2. Open PowerShell as Administrator in the extracted folder.
3. Run:
   .\installer\Install-To-D.ps1 -PluginBundlePath ".\Hunterice Records - GBDV-1.vst3"
4. Open FL Studio > Options > Manage plugins > Find installed plugins.

To choose another destination, pass -InstallRoot "E:\Audio\VST3".
To remove the link but keep the plugin files, run .\installer\Uninstall.ps1.
To remove both, run .\installer\Uninstall.ps1 -RemovePluginFiles.

Only the small symbolic-link entry resides in the standard VST3 folder on C:; the actual plug-in bundle is stored on the selected drive. The installer refuses to overwrite an unrelated real VST3 folder.

## Project documentation

- [Implementation Status](docs/IMPLEMENTATION_STATUS.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Effect Catalogue Standard](docs/EFFECT_CATALOG_STANDARD.md)

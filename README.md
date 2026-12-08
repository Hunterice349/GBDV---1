# HUNTERICE RECORDS - GBDV-1

A compact, modular, professional multi-effects audio processor by Hunterice Records.

## Current target

- Product and VST3 display name: **Hunterice Records - GBDV-1**.
- Windows x64 VST3, with FL Studio as the primary host-validation target.
- JUCE 8.0.6 and CMake.
- Audio FX only in the current product phase.
- Searchable effect catalogue and modular pedalboard architecture.
- Up to 12 simultaneously active FX modules as a design target.
- Genre/subculture pedalboards and visual-only skins.
- Compact core binary target of approximately 2 MB; optional large resources are separate.

## Windows installation on another drive

The Windows build now produces a separate **D-drive installer package**. It stores the actual VST3 bundle on the selected drive (default: D:\Hunterice Audio\VST3) and creates a symbolic link in Windows' standard VST3 directory on C:. This is necessary because FL Studio's documented Windows VST3 scan locations are fixed system locations; its custom search folders are intended for VST2, not arbitrary VST3 folders.

1. Download and extract the Hunterice-Records-GBDV-1-D-Drive-Installer Actions artifact.
2. Open PowerShell as Administrator in the extracted folder.
3. Run:
   .\installer\Install-To-D.ps1 -PluginBundlePath ".\Hunterice Records - GBDV-1.vst3"
4. Open FL Studio > Options > Manage plugins > Find installed plugins.

To choose another destination, pass -InstallRoot "E:\Audio\VST3".
To remove the link but keep the plugin files, run .\installer\Uninstall.ps1.
To remove both, run .\installer\Uninstall.ps1 -RemovePluginFiles.

Only the small symbolic-link entry resides in the standard VST3 folder on C:; the actual plug-in bundle is stored on the selected drive. The installer refuses to overwrite an unrelated real VST3 folder.

## Current implementation status

The current plugin foundation builds as a Windows x64 VST3 and has been confirmed by the user to load and pass audio in FL Studio. The first functional effect is Overdrive with DSP, APVTS controls and tests. The D-drive installer packaging is an installation convenience and does not change the audio processor.

See [Implementation Status](docs/IMPLEMENTATION_STATUS.md), [Architecture](docs/ARCHITECTURE.md) and [Effect Catalogue Standard](docs/EFFECT_CATALOGUE_STANDARD.md).

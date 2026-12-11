# Skin collections

The plug-in presents one unified skin library containing:

1. **Chassis finishes** — Ironworks, Neon Ember, Aurora, Cyber Pulse, Gothic Street, Punk Riot, Skate Underground, Doom Ritual, Black Electron and Porcelain Studio.
2. **Factory photographic artwork** — the 40 legacy embedded images, preserved for existing builds and saved UI selections.
3. **Photo skin library** — all 114 reviewed images from the numbered inbox. These are packaged beside the VST3 bundle, not embedded in it, so the plug-in binary remains small.
4. **User skins** — PNG, JPG/JPEG and GIF files added by the user.

## User-writable skin folder

On Windows the installer copies the 114 photo skins to:

`%APPDATA%\\Hunterice Audio\\GBDV-1\\Skins`

Users can add their own supported image files directly to this folder. Open **SKIN LIBRARY** and refresh/reopen it to see new images. Imported artwork is applied across the chassis and saved with the plug-in state.

The previous `CustomSkins` folder is migrated into `Skins` on first launch; original files are left untouched.

## Safety and size

- Keep the 40 embedded legacy images intact until the new library has been tested in Windows CI and FL Studio.
- The 114-photo collection stays outside the VST3 binary; do not add it to JUCE BinaryData.
- Supported image formats: PNG, JPG/JPEG and GIF.
- The gallery validates image headers and limits file size/dimensions before decoding. It caches only a small number of previews.

# Skin library

The plugin exposes one unified **SKINS** browser containing exactly:

- **10 built-in factory finishes** (including Aurora, Cyber Pulse and Black Electron).
- **114 curated photo skins**, with descriptive display names and catalogue metadata.

The 114 original source images are embedded directly in the Windows VST3. The build preserves their original pixels and file quality; it does not downscale or recompress the artwork. Gallery previews are downsampled only for display.

Legacy images under `archive/` are retained in source control solely for historical rollback. They are not listed in CMake, embedded in the plugin, or shown in the SKINS browser.

The browser is intentionally limited to the built-in finishes and the 114 curated photo skins. User-imported images and duplicate skin libraries are not part of the product UI.

The catalogue source of truth is `skin-library.json`; its `source` fields map IDs 1–114 to the numbered files in `inbox/`.
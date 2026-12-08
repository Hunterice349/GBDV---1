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

## Current implementation status

The current plugin foundation builds as a Windows x64 VST3 and has been confirmed by the user to load and pass audio in FL Studio. The first additive architecture increment introduces a static, searchable effect metadata registry. The registry is not an effects processor: actual DSP modules, parameter automation, chain execution and state persistence are subsequent implementation stages.

See [Implementation Status](docs/IMPLEMENTATION_STATUS.md), [Architecture](docs/ARCHITECTURE.md) and [Effect Catalogue Standard](docs/EFFECT_CATALOG_STANDARD.md).

# Effect Catalogue Standard

## Required metadata

Every catalogue entry must define a permanent unique ID, display name, primary category, DSP algorithm family, search tags, concise description and implementation status. Once DSP exists, it must also define supported channel layouts, latency, tail characteristics, parameter schema and parameter schema version.

## Search behavior

The local FX Browser searches ID, display name, category, algorithm family and tags. Search is case-insensitive, deterministic and offline. The metadata catalogue is static and small; it must not load artwork, audio files or DSP resources just to display search results.

## Status rules

- planned: metadata or product design exists; no usable DSP implementation.
- inDevelopment: DSP work has started but is not ready for general use.
- implemented: functional DSP exists and passes module-level tests.
- tested: module tests plus relevant host/quality validation have been completed.

Do not label a planned effect as available in the UI. The first registry revision intentionally lists planned entries only.

## Uniqueness rules

Different names alone do not justify separate effects. A new effect identity requires a meaningfully distinct algorithm, behavior, routing role or user-controllable sonic result. Genre pedalboards may reuse the same effect with different settings and ordering without duplicating its algorithm.

## Resource rules

Small metadata belongs in the core. Large impulse responses, extended skins and heavyweight optional assets belong in separately versioned packs. Resource absence must never crash plugin loading or invalidate the saved chain; the plugin must report a missing resource and retain the user's settings.

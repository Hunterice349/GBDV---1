# Effect Catalogue Standard

## Required metadata

Every catalogue entry must define a permanent unique ID, display name, primary category, DSP algorithm family, search tags, concise description and implementation status. Once DSP exists, it must also define supported channel layouts, latency, tail characteristics, parameter schema and parameter schema version.

## Search behavior

The local FX Browser searches ID, display name, category, algorithm family, tags and description. Search is case-insensitive, deterministic, offline and allocation-free. Every whitespace-separated term must match at least one metadata field on the same effect entry. The result order follows catalogue order and the caller-provided result capacity is always respected.

An empty or whitespace-only query returns the catalogue in its declared order. Search never loads artwork, audio files or DSP resources.

## Status rules

- planned: metadata or product design exists; no usable DSP implementation.
- inDevelopment: DSP work has started but is not ready for general use.
- implemented: functional DSP exists and passes module-level tests.
- tested: module tests plus relevant host/quality validation have been completed.

Only implemented and tested entries are available effects. Planned and inDevelopment entries must not be presented as ready-to-use modules. Overdrive and Fuzz are currently marked tested following automated validation and user confirmation in FL Studio; the remaining entries are planned.

## Uniqueness rules

Different names alone do not justify separate effects. A new effect identity requires a meaningfully distinct algorithm, behavior, routing role or user-controllable sonic result. Genre pedalboards may reuse the same effect with different settings and ordering without duplicating its algorithm.

## Resource rules

Small metadata belongs in the core. Large impulse responses, extended skins and heavyweight optional assets belong in separately versioned packs. Resource absence must never crash plugin loading or invalidate the saved chain; the plugin must report a missing resource and retain the user's settings.

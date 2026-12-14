# Reconstruction programme — next-stage status

## Completed in this stage

- Empress Drive: functional signal path translated into a proposed stage-level circuit concept and DSP processing contract, parameter mapping, gate design, automated tests and implementation gates.
- AFOT LTL-03: exact-unit identification worksheet and evidence-based decision matrix; no architecture chosen prematurely.
- BigSky MX: dual-engine interface, algorithm family plan, six routing modes, IR ingestion pipeline, real-time safety constraints and validation matrix.

## Explicit non-claims

- No document is an original manufacturer schematic.
- No component values are invented.
- No AFOT/Rowin identity equivalence is assumed.
- No BigSky MX proprietary algorithm or factory IR is copied.
- No plugin source, GUI, CMake, CI workflow or stable branch is modified.

## Next implementation order

1. Empress Drive DSP prototype in an isolated research module and offline test harness; do not integrate into the shipping plugin yet.
2. Obtain AFOT exact-unit photos/measurements before choosing analog or digital implementation.
3. Build BigSky MX stereo routing harness, then one Room FDN engine, before expanding algorithms.

## Required physical/reference inputs

- Empress Drive: clean DI and processed captures at known settings; PCB images if circuit-level reconstruction is required.
- AFOT: exact model label, top/bottom and both PCB-side photos.
- BigSky MX: dry/wet stereo impulse captures, one per routing mode and representative algorithm settings.

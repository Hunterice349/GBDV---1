# Pedal hardware research archive

**Branch:** `research/pedal-hardware-archive`  
**Parent:** `feature/slot-runtime-implementation`  
**Scope:** 24 pedal models for GBDV research and future JUCE/DSP emulation.

This archive is the working index for schematics, service documentation, PCB evidence, component identification, listening references and independent reconstruction.

## Important: what is and is not included

- This first archive commit publishes the research register, source links, evidence classifications, reconstruction plan and documentation templates.
- It does **not** contain original PCB photographs or third-party PDF scans that were not supplied to this repository or whose redistribution permission is not established.
- A link to a public document does not grant permission to mirror it or use its circuit commercially.
- No missing schematic is fabricated. A model marked `NOT FOUND` moves to independent reconstruction using verified product documentation, measurements, repeatable audio captures and (when available) user-supplied photographs.
- A teardown from a different model is never relabelled as the target model.

## Contents

- [24-model register](PEDAL_REGISTER.csv)
- [Model-by-model technical notes](MODEL_NOTES.md)
- [Reconstruction workflow](RECONSTRUCTION_WORKFLOW.md)
- [PCB evidence folder policy](BOARDS/README.md)
- [Schematics and service-document policy](SCHEMATICS/README.md)
- [Sources and licensing rules](SOURCES_AND_LICENSES.md)

The earlier research index remains at [docs/PEDAL_SCHEMATICS/README.md](../PEDAL_SCHEMATICS/README.md).

## Evidence labels

| Label | Meaning |
|---|---|
| EXACT SCHEMATIC LEAD | Model-specific circuit/service diagram located; hardware revision still needs matching. |
| PARTIAL / REVERSE ENGINEERING | Model-specific reverse-engineering information exists, but completeness or revision is uncertain. |
| PCB REVERSE ENGINEERING | Model-specific board photos/component analysis exist, but no verified complete schematic. |
| SERVICE / PRODUCT DOCUMENTATION | Manuals, specifications, controls or repair notes; not necessarily a circuit diagram. |
| NOT FOUND | No reliable model-specific circuit/PCB evidence currently confirmed. |
| RECONSTRUCTION TARGET | Proceed with independent black-box or circuit reconstruction instead of repeating low-yield searches. |

## Next operating rule

Do not repeat the same broad search indefinitely. After one targeted search pass across manufacturer support, repair communities, teardown/video sources and certification records, record the result and move to reconstruction. Reopen the search only when a new exact identifier, PCB marking, revision or source lead appears.

## Safety boundary

Research documentation only. This branch must not modify plugin DSP, GUI, CMake, workflows or release branches.

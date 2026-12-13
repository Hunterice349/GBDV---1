# GBDV Firmware Architect

GBDV Firmware Architect is the hardware-extension architecture for prompt-driven
creation of audio-effect firmware. The user describes the desired sound and
behaviour; the AI translates that request into a target-specific DSP design,
source project, build configuration, test plan and firmware package.

## Important compatibility rule

There is no safe universal firmware image for "any effect processor". Hardware
differs in CPU/ISA, memory map, audio codec, clocks, DMA, bootloader, pinout,
power sequencing, flash layout and vendor signing requirements. GBDV therefore
uses a **target profile + hardware adapter** model. A device is supported only
when its exact board revision, toolchain, audio I/O and flashing/recovery method
have a verified profile. Unknown devices may receive a portable source project
or a feasibility report, but must never receive a guessed flash image.

## User workflow

1. User describes the sound or feature in natural language.
2. AI proposes a DSP graph and plain-language summary.
3. Target resolver selects a verified hardware profile (or reports what is
   missing); it never guesses a CPU, board revision or memory map.
4. Code generator creates source only for the selected target adapter.
5. The isolated build service compiles the image with a pinned toolchain.
6. Static checks, unit tests, DSP stress tests, memory/CPU budget checks and
   target-specific tests run before packaging.
7. The release manifest records exact target ID, board revision, version,
   image size, audio format, SHA-256 and signing-key ID.
8. The user reviews the result and explicitly approves installation.
9. A target-specific flasher re-identifies the connected device, verifies the
   signature and hash, checks backup/recovery, then performs the update.
10. Health checks confirm boot and audio I/O. If checks fail, use the device's
    verified dual-bank rollback or bootloader recovery path.

## Safety boundaries

- Never flash from the DAW audio thread.
- Never let a prompt directly execute shell commands or arbitrary code on the
  user's computer.
- Build in an isolated, resource-limited worker with no access to the DAW.
- The plugin's live DSP remains untouched while a firmware project is built.
- Require an exact hardware identity and board revision before installation.
- Require signed images when the target supports/mandates secure boot.
- Require a verified backup and recovery path before any write operation.
- Prefer dual-bank/A-B updates. If a board has no reliable recovery path, block
  automated flashing and provide a source/build package only.
- Keep the previous firmware image and release metadata for rollback.
- Never bypass vendor bootloader locks, secure boot, licensing or access controls.

## Adapter contract

Each supported target needs a separately reviewed adapter containing:
- immutable target ID and supported board revisions;
- CPU architecture, clock, flash/RAM sizes and linker/memory layout;
- audio codec, sample rates, channel count, block size and DMA constraints;
- pinned compiler/toolchain and vendor SDK versions;
- DSP runtime/HAL bindings and hardware-specific peripheral initialization;
- supported programming transport and bootloader protocol;
- signing requirements, backup procedure, recovery procedure and rollback test.

Initial architecture families can include ARM Cortex-M, ARM Cortex-A, SHARC,
Xtensa and RISC-V, but architecture support alone is not device support. Each
specific board still requires its own verified adapter.

## Current implementation status

The repository now contains a target-profile data model and a fail-closed
validation gate for package compatibility and installation prerequisites.
It does **not** yet contain a hardware flasher, compiler sandbox, AI code
generator, cryptographic signer/verifier or any certified board adapter.
Those components must be added and tested per exact hardware target. This
prevents the UI from promising universal flashing before it is technically
possible and safe.

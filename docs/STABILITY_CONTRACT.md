# GBDV-1 Stability Contract

## Non-negotiable priority

**The plugin must continue to load, open, and operate correctly in FL Studio on Windows.**
Host compatibility and audio reliability take priority over new effects, skins, visual polish, packaging convenience, and release speed.

A change is not considered finished merely because it looks correct or compiles.

## Protected areas

Unless a task explicitly requires a carefully reviewed change, preserve:

- The JUCE plugin target, VST3 identity, manufacturer/plugin codes, and build configuration.
- Audio bus layouts, channel negotiation, and mono/stereo handling.
- APVTS parameter IDs, parameter types/ranges/defaults, and preset/state compatibility.
- Audio processing and routing, including bypass, latency, and real-time safety.
- Editor construction, component lifetime, attachment lifetime, and resize/layout safety.
- Existing user settings and backward-compatible state restoration.

Visual-only work must not change DSP, audio routing, parameter definitions, or plugin identity.

## Required validation before accepting a change

1. Configure and build the Windows x64 VST3 Release target.
2. Run the complete available DSP/unit test suite.
3. Check that the produced VST3 bundle has the expected plugin binary and bundle structure.
4. Scan distributable files with Microsoft Defender; publish no package if a threat is detected.
5. Verify package hashes and retain build provenance where supported.
6. Install the exact produced VST3 build and test it in FL Studio on Windows:
   - FL Studio discovers and loads the plugin without a crash.
   - The editor opens, closes, reopens, and resizes without crashing or broken layout.
   - Audio passes correctly in mono and stereo.
   - Controls, bypass, presets/state restore, and automation behave correctly.
   - Repeated project load/save/reopen does not break the plugin.

## Evidence and release rule

- CI success proves only the checks actually run by CI. It does **not** prove successful operation inside FL Studio.
- Do not claim FL Studio compatibility has been verified until the exact build has been tested in FL Studio.
- Do not merge or replace a known-good build while required checks are failing, pending, or unverified.
- Keep changes small and isolated. Prefer preserving a known-good baseline and reverting a risky change over shipping a regression.
- Never ask the user to disable antivirus or SmartScreen to install the plugin.

## Current project priority

Windows + FL Studio VST3 compatibility is the release gate. Other hosts/platforms are secondary until this gate is satisfied.

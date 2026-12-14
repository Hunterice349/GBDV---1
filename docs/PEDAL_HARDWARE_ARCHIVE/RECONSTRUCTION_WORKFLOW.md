# Independent reconstruction workflow

Use this workflow when an exact schematic or reliable PCB teardown cannot be found. Do not keep repeating the same generic web searches.

## Phase A — Freeze the identity
1. Record exact model name, suffix, serial/date code and visible revision.
2. Collect manufacturer manual, official specs, support notes and control layout.
3. Separate confirmed facts from retailer claims and forum anecdotes.
4. Do not assume a related pedal, clone, later revision or same-brand device is electrically equivalent.

## Phase B — Evidence capture
1. Photograph top, bottom, both PCB sides and all connectors in focus.
2. Include a scale and neutral lighting; do not remove components unless authorized.
3. Record every legible IC, transistor, diode, op-amp, codec, memory, transformer and inductor marking.
4. Record supply voltage, polarity, current draw and power-up behavior.
5. Keep original unedited photos; add annotated copies separately.

## Phase C — Black-box measurements
Use a repeatable interface and calibrated levels. Save dry DI and processed recordings together with a metadata file.

Analog units:
- input/output impedance and level;
- frequency response and control sweeps;
- clipping threshold and waveform shape;
- harmonic spectrum and intermodulation;
- noise, DC offset, bypass and headroom;
- compressor detector/attack/release curves where relevant.

Digital units:
- latency and jitter;
- sample-rate and buffer behavior;
- impulse response and stereo correlation;
- modulation waveform/rate/depth;
- pitch tracking, note transitions and polyphonic behavior;
- mode-specific wet/dry routing and tail behavior;
- loop timing, overdub, undo/redo and reverse semantics where relevant.

## Phase D — Clean-room model
1. Implement from public functional behavior and independently measured input/output data.
2. Use generic or independently designed building blocks where circuit details are unavailable.
3. Keep a provenance note for every borrowed reference and every inferred parameter.
4. Never copy a restricted schematic or non-commercial DIY design into a commercial implementation without permission.
5. Label inferred values as estimates; do not present them as original component values.

## Phase E — Validation
1. Use identical DI source, instrument, tuning, pickup, gain, sample rate and buffer.
2. Match loudness before comparing tone.
3. Compare waveform, spectrum, envelope, latency and stereo image.
4. Run multiple settings and input levels, not one showcase preset.
5. Keep reference captures and scripts separate from plugin source code.
6. Only claim a close match after repeatable measurements support it.

## Search stop rule
After one targeted pass through manufacturer support, service/repair communities, teardown videos and certification records, log the result. Resume searching only when a new exact identifier, board marking, revision or credible lead appears. Otherwise proceed to measurement and independent reconstruction.

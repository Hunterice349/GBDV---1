# Fuzz pedal — first reference

Place the first Fuzz pedal image in this folder.

The initial control layout described by the user:
- `FUZZ` — distortion amount / character control.
- `VOLUME` — output level.
- One footswitch — effect on/off.

The image will be inspected before implementation. We will identify the likely pedal/model where possible, then audit the existing plugin's parameter, slot, bypass, state, and DSP architecture before deciding what must change. Do not assume the reference image alone proves the circuit topology.

Suggested filename: `Fuzz_reference.png` (or keep your already chosen filename).

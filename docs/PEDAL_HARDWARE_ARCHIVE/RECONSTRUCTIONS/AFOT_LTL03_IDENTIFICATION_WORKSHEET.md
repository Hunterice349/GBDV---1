# AFOT LTL-03 — hardware identification and measurement worksheet

**Purpose:** resolve exact product identity and architecture before designing a circuit.  
**Current status:** awaiting exact-unit evidence. AFOT LTL-03 / Rowin LTL-03 equivalence is not proven.

## A. Unit identity

| Field | Record |
|---|---|
| Brand printed on enclosure | |
| Exact model text | |
| Serial / batch | |
| PCB revision / date code | |
| Number and labels of controls | |
| Footswitch labels | |
| Input/output/headphone labels | |
| Power label and polarity | |
| Measured current draw | |

## B. Required photo set

- Top enclosure, straight-on and readable.
- Bottom label and serial.
- Rear/side I/O and power markings.
- PCB component side, perpendicular, high resolution.
- PCB solder side, perpendicular, high resolution.
- Close-ups of every IC marking and PCB revision.
- Connector/wire routing before disassembly changes.

Do not power or probe an opened pedal unless qualified to do so. Never short supply rails; disconnect power before continuity measurements.

## C. Architecture decision matrix

| Observation | Supports | Does not prove |
|---|---|---|
| Audio codec + ADC/DAC + DSP/MCU | digital audio path | exact DSP algorithm |
| Op-amps/transistors/diodes only in audio path | analog path | exact clipping topology |
| Relay or mechanical switch bypass | relay/true bypass | effect path architecture |
| Separate headphone driver/filter | dedicated headphone path | cabinet simulation by itself |
| Repeatable processing latency | digital path likely | exact sample rate/bit depth |

## D. Audio measurements

1. Bypass transfer and latency.
2. Effect-on latency with impulse/loopback.
3. Input impedance and output impedance.
4. Noise floor at idle and with input terminated.
5. Frequency response at neutral EQ.
6. Each EQ knob isolated at min/mid/max.
7. DIST sweep at low, nominal and hot input.
8. TOP BOOST off/on, loudness matched.
9. OUT1/OUT2 channel relationship.
10. Headphone response compared with line outputs.

## E. Stop conditions

- Do not use Rowin LTL-03 component values as AFOT values until physical identity/revision is matched.
- Do not infer analog/digital from a retailer title alone.
- Do not call a generic metal distortion an AFOT clone.
- If exact hardware cannot be obtained, publish the result as a generic high-gain pedal model with transparent provenance.

# GBDV AI Studio — in-plugin architecture

## Product direction

GBDV is intended to present one integrated workspace inside the plug-in window:
a professional multi-effects audio processor plus an AI creation environment.
The user should not need a separate day-to-day desktop application to design
pedals, assemble pedalboards, analyse reference media or manage projects.

## Size boundary

The VST3/AU binary is a thin host-facing shell. The design target is approximately
5 MB and the hard requirement is no more than 10 MB for the plug-in binary/bundle
as measured by the release workflow. Large local models, generated artwork,
reference media and optional runtimes are installed or stored separately.
The 10 MB limit must not be interpreted as a limit on the complete local
installation.

## Runtime separation

- The plug-in audio callback owns only real-time DSP and lock-free parameter/state
  handoff. It must never wait for AI, file I/O, network access, model inference,
  compilation, UI work or a mutex held by a non-audio thread.
- The in-window AI workspace communicates with a separately hosted local runtime
  through a versioned, asynchronous IPC contract.
- The runtime is optional. If absent or stopped, the plug-in must continue to
  load, restore projects and process audio normally.
- No network endpoint is required for local operation. Any future online provider
  must be explicitly optional and must not be a dependency of audio processing.
- Image/audio references are handled outside the audio callback and remain local
  unless the user explicitly exports them.

## Workspace capabilities planned

1. Natural-language assistant and local knowledge retrieval.
2. Pedal creation from prompts and reference images.
3. Pedalboard construction, instance routing and cable presentation.
4. Image generation, restoration and asset management.
5. Audio reference analysis and DSP design assistance.
6. Firmware project generation only for verified hardware target profiles.
7. Project snapshots, branches, undo/redo and recovery tools.

A capability is not considered implemented until its local model/tool adapter,
input validation, output validation, UI workflow and tests exist. The initial
embedded AI Studio view is a UI foundation only: it does not yet run inference,
send prompts, generate images, alter DSP or compile firmware.

## Host compatibility

The UI uses JUCE components and the plug-in editor lifecycle; it does not create
a second audio device or replace the host's transport/audio graph. The same
VST3 remains loadable in supported Windows, Linux and macOS DAWs. AU remains
macOS-only. Host-specific sizing and editor teardown must be tested separately.

## Recovery

Recovery logic must distinguish a recoverable plug-in state/DSP fault from a
host-process crash. In-process recovery can validate and restore plug-in state
while the host remains alive. A DAW process crash requires an optional external
local recovery helper; a plug-in cannot execute code after its host process has
terminated. Recovery must never alter the host's audio thread or silently
overwrite the last known-good project snapshot.

## Current implementation stage

The embedded AI Studio can select local reference files and submit WAV references
to the optional GBDV Runtime at `127.0.0.1:8765`. The JUCE client performs file
loading and loopback TCP/HTTP I/O on a dedicated background ThreadPool worker.
It uses bounded upload/response sizes, a connection timeout, and no redirects.
The returned deterministic signal metrics and rule-based suggestions are shown
in the AI Studio conversation.

This is a research-stage integration and the runtime must be started separately.
It is not trained AI inference and does not yet accept natural-language prompts
for generation. No runtime request originates from the audio callback, and the
analysis result cannot write DSP parameters, presets, pedalboard state or
processor state. If the runtime is absent, the request fails in the UI while the
plug-in continues normal audio processing.

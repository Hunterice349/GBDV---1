# GBDV AI Runtime — isolated prototype

This is the first executable backend slice for the embedded AI Studio. It is
intentionally separate from the JUCE plug-in and does not change the audio
processor, plug-in binary, CMake configuration or host audio callback.

## Current capability

A dependency-free Python 3 service accepts uncompressed PCM WAV over loopback
and returns deterministic signal measurements plus conservative starting-point
recommendations. It reports sample rate, channel count, duration, peak/RMS,
crest factor, zero-crossing rate, near-full-scale fraction and per-channel RMS.

**This is not trained AI inference.** It is a testable analysis baseline that
lets the UI/runtime protocol be developed honestly before selecting and
integrating a local model.

## Run

```sh
python3 research/AIStudioRuntime/server.py --port 8765
```

The service binds only to `127.0.0.1`, never to a LAN/public interface.

Health:
```sh
curl http://127.0.0.1:8765/v1/health
```

Analyze a WAV:
```sh
curl -X POST -H "Content-Type: audio/wav" --data-binary @reference.wav \
  http://127.0.0.1:8765/v1/analyze-audio
```

## API contract v1

- `GET /v1/health`: runtime readiness and explicit `inference: false`.
- `POST /v1/analyze-audio`: raw WAV bytes, `Content-Type: audio/wav`.
- Response: JSON with `schema_version`, `analysis`, `recommendations`,
  and `limitations`.
- Limits: 32 MiB, 180 seconds, mono/stereo, 8–192 kHz, uncompressed PCM.
- No CORS, no remote bind, no network provider, no automatic file upload.
- The plug-in audio callback must never call this service.

## Next integration boundary

The JUCE AI Studio should use a background worker/child process and asynchronous
IPC with bounded timeouts. UI controls may submit references; DSP/audio threads
must remain completely unaware of the runtime. Runtime absence must leave the
plug-in fully usable. Model inference, model packaging and AI-driven parameter
writes remain future stages requiring separate validation and explicit user
approval.


## JUCE AI Studio integration (research branch)

The isolated JUCE workspace now exposes an `ANALYZE WAV` action. It sends the
first selected `.wav` reference to the fixed loopback endpoint using a single
background ThreadPool worker. Requests are limited to 32 MiB, use a 2.5 s
connection timeout, follow no redirects, and cap responses at 256 KiB.

The result is rendered as text in the AI Studio conversation. Runtime failures
are shown in the UI. No request is made from the audio callback, and analysis
does not write plug-in parameters, presets, pedalboard state or DSP state.
Only the research branch is wired to this client until Windows build and
pluginval checks pass.

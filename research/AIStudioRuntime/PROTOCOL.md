# AI Studio local runtime protocol v1

Base URL: `http://127.0.0.1:8765` (loopback only).

## Health

`GET /v1/health`

```json
{"service":"gbdv-ai-runtime","status":"ready","schema_version":"1.0","inference":false}
```

## Reference audio analysis

`POST /v1/analyze-audio`

Headers: `Content-Type: audio/wav`; body is the raw WAV file, not multipart.

Success response fields:
- `schema_version`: protocol version string.
- `analysis`: numeric signal measurements and source metadata.
- `recommendations`: array of {area, suggestion, confidence}.
- `limitations`: explicit scope disclaimers.

Errors use JSON `error` and optional `message`. The client must handle
non-2xx responses, unavailable runtime, malformed JSON, timeouts and schema
version mismatch. Never block the audio callback waiting for a response.

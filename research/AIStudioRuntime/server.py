#!/usr/bin/env python3
"""Dependency-free, loopback-only GBDV reference-audio analysis prototype."""
from __future__ import annotations
import argparse
import json
import math
import os
import struct
import wave
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from typing import Any

MAX_UPLOAD = 32 * 1024 * 1024
MAX_SECONDS = 180
HOST = "127.0.0.1"


def decode_pcm(raw: bytes, width: int) -> list[float]:
    if width == 1:
        return [(b - 128) / 128.0 for b in raw]
    if width == 2:
        n = len(raw) // 2
        return [v / 32768.0 for (v,) in struct.iter_unpack("<h", raw[:n * 2])]
    if width == 3:
        out = []
        for i in range(0, len(raw) - 2, 3):
            value = raw[i] | (raw[i + 1] << 8) | (raw[i + 2] << 16)
            if value & 0x800000:
                value -= 0x1000000
            out.append(value / 8388608.0)
        return out
    if width == 4:
        n = len(raw) // 4
        return [v / 2147483648.0 for (v,) in struct.iter_unpack("<i", raw[:n * 4])]
    raise ValueError("Unsupported PCM sample width; expected 8/16/24/32-bit PCM")


def analyze_wav(payload: bytes) -> dict[str, Any]:
    if not payload or len(payload) > MAX_UPLOAD:
        raise ValueError("Audio must be between 1 byte and 32 MiB")
    try:
        import io
        with wave.open(io.BytesIO(payload), "rb") as wav:
            channels, rate, width = wav.getnchannels(), wav.getframerate(), wav.getsampwidth()
            frames, compression = wav.getnframes(), wav.getcomptype()
            if compression != "NONE":
                raise ValueError("Only uncompressed PCM WAV is supported")
            if channels not in (1, 2):
                raise ValueError("Only mono and stereo WAV are supported")
            if rate < 8000 or rate > 192000:
                raise ValueError("Sample rate must be between 8 and 192 kHz")
            if frames <= 0 or frames / rate > MAX_SECONDS:
                raise ValueError("Audio duration must be between 0 and 180 seconds")
            samples = decode_pcm(wav.readframes(frames), width)
    except (wave.Error, EOFError, struct.error) as exc:
        raise ValueError("Invalid or unsupported WAV file") from exc

    if len(samples) != frames * channels:
        raise ValueError("Truncated WAV data")
    peak = 0.0
    sum_sq = 0.0
    clipped = 0
    crossings = 0
    count = 0
    previous = [0.0] * channels
    channel_energy = [0.0] * channels
    for i, sample in enumerate(samples):
        if not math.isfinite(sample):
            raise ValueError("Non-finite audio sample")
        ch = i % channels
        value = max(-1.0, min(1.0, sample))
        magnitude = abs(value)
        peak = max(peak, magnitude)
        sum_sq += value * value
        channel_energy[ch] += value * value
        clipped += magnitude >= 0.999
        if count >= channels and ((previous[ch] < 0.0 <= value) or (previous[ch] >= 0.0 > value)):
            crossings += 1
        previous[ch] = value
        count += 1

    rms = math.sqrt(sum_sq / max(1, count))
    rms_dbfs = 20.0 * math.log10(max(rms, 1.0e-9))
    peak_dbfs = 20.0 * math.log10(max(peak, 1.0e-9))
    crest_db = peak_dbfs - rms_dbfs
    duration = frames / rate
    zcr = crossings / max(1, frames - 1) / channels
    recommendations = []
    if rms_dbfs < -30:
        recommendations.append({"area": "input", "suggestion": "Increase input gain before adding distortion; the reference level is low.", "confidence": "medium"})
    elif rms_dbfs > -9:
        recommendations.append({"area": "input", "suggestion": "Reduce input gain or add headroom before high-gain stages.", "confidence": "medium"})
    else:
        recommendations.append({"area": "input", "suggestion": "Reference level is in a workable range; level-match before tone comparisons.", "confidence": "medium"})
    if clipped / max(1, count) > 0.001:
        recommendations.append({"area": "dynamics", "suggestion": "The reference contains frequent near-full-scale peaks; check for clipping and preserve headroom.", "confidence": "high"})
    if crest_db > 18:
        recommendations.append({"area": "dynamics", "suggestion": "High crest factor: try gentle compression only if a denser sound is desired.", "confidence": "low"})
    elif crest_db < 8:
        recommendations.append({"area": "dynamics", "suggestion": "Low crest factor: avoid excessive additional compression.", "confidence": "low"})
    if zcr > 0.18:
        recommendations.append({"area": "tone", "suggestion": "High zero-crossing rate suggests substantial upper-frequency content or noise; inspect EQ before adding presence.", "confidence": "low"})
    return {
        "schema_version": "1.0",
        "analysis": {
            "sample_rate_hz": rate, "channels": channels, "duration_seconds": round(duration, 4),
            "peak_dbfs": round(peak_dbfs, 2), "rms_dbfs": round(rms_dbfs, 2),
            "crest_factor_db": round(crest_db, 2), "zero_crossing_rate": round(zcr, 5),
            "near_full_scale_fraction": round(clipped / max(1, count), 6),
            "channel_rms": [round(math.sqrt(e / frames), 6) for e in channel_energy],
        },
        "recommendations": recommendations,
        "limitations": [
            "This prototype uses deterministic signal metrics and rules, not a trained AI model.",
            "It does not identify instruments, chords, pedals, cabinets or exact tone matches.",
            "Recommendations are starting points; audition and level-match them.",
        ],
    }


class Handler(BaseHTTPRequestHandler):
    server_version = "GBDV-AI-Runtime/0.1"

    def _json(self, status: int, data: dict[str, Any]) -> None:
        body = json.dumps(data, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self) -> None:
        if self.path == "/v1/health":
            self._json(200, {"service": "gbdv-ai-runtime", "status": "ready", "schema_version": "1.0", "inference": False})
        else:
            self._json(404, {"error": "not_found"})

    def do_POST(self) -> None:
        if self.path != "/v1/analyze-audio":
            self._json(404, {"error": "not_found"})
            return
        if self.headers.get("Content-Type", "").split(";")[0].strip().lower() != "audio/wav":
            self._json(415, {"error": "content_type_must_be_audio_wav"})
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
        except ValueError:
            self._json(400, {"error": "invalid_content_length"})
            return
        if length <= 0 or length > MAX_UPLOAD:
            self._json(413, {"error": "upload_size_limit_exceeded"})
            return
        try:
            payload = self.rfile.read(length)
            if len(payload) != length:
                raise ValueError("Incomplete request body")
            self._json(200, analyze_wav(payload))
        except ValueError as exc:
            self._json(400, {"error": "invalid_audio", "message": str(exc)})

    def log_message(self, fmt: str, *args: Any) -> None:
        # Keep local reference filenames and request bodies out of logs.
        return


def main() -> None:
    parser = argparse.ArgumentParser(description="GBDV local reference-audio analysis runtime")
    parser.add_argument("--port", type=int, default=8765)
    args = parser.parse_args()
    if not 1024 <= args.port <= 65535:
        parser.error("port must be between 1024 and 65535")
    server = ThreadingHTTPServer((HOST, args.port), Handler)
    print(f"GBDV AI Runtime listening only on http://{HOST}:{args.port}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()

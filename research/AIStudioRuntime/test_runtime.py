import io
import math
import struct
import unittest
import wave

from server import analyze_wav


def make_wav(samples, channels=1, rate=48000, width=2):
    buffer = io.BytesIO()
    with wave.open(buffer, "wb") as w:
        w.setnchannels(channels)
        w.setsampwidth(width)
        w.setframerate(rate)
        if width == 2:
            raw = b"".join(struct.pack("<h", max(-32768, min(32767, int(x * 32767)))) for x in samples)
        else:
            raise AssertionError("test helper only writes 16-bit PCM")
        w.writeframes(raw)
    return buffer.getvalue()


class RuntimeTests(unittest.TestCase):
    def test_silence_is_finite_and_reports_low_level(self):
        result = analyze_wav(make_wav([0] * 4800))
        metrics = result["analysis"]
        self.assertTrue(math.isfinite(metrics["rms_dbfs"]))
        self.assertLess(metrics["rms_dbfs"], -100)
        self.assertTrue(any(x["area"] == "input" for x in result["recommendations"]))

    def test_tone_reports_expected_metadata(self):
        samples = [0.25 * math.sin(2 * math.pi * 440 * i / 48000) for i in range(48000)]
        result = analyze_wav(make_wav(samples))
        self.assertEqual(result["analysis"]["sample_rate_hz"], 48000)
        self.assertEqual(result["analysis"]["channels"], 1)
        self.assertAlmostEqual(result["analysis"]["duration_seconds"], 1.0, places=3)
        self.assertAlmostEqual(result["analysis"]["peak_dbfs"], -12.04, delta=0.1)

    def test_stereo_channels_are_reported_separately(self):
        interleaved = []
        for i in range(4800):
            interleaved.extend((0.2 * math.sin(i), 0.05 * math.sin(i)))
        result = analyze_wav(make_wav(interleaved, channels=2))
        left, right = result["analysis"]["channel_rms"]
        self.assertGreater(left, right * 3)

    def test_invalid_payload_rejected(self):
        with self.assertRaises(ValueError):
            analyze_wav(b"not a wav")

    def test_empty_payload_rejected(self):
        with self.assertRaises(ValueError):
            analyze_wav(b"")


if __name__ == "__main__":
    unittest.main()

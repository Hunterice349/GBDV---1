#include "PedalModDSP.h"

#include <algorithm>
#include <cmath>

namespace ufx
{
namespace
{
constexpr double twoPi = 6.28318530717958647692;
constexpr float safePeak = 12.0f;
}

void PedalModDSP::Smoothed::reset(float value) noexcept
{
    current = target = value;
    step = 0.0f;
    remaining = 0;
}
void PedalModDSP::Smoothed::set(float value, int samples) noexcept
{
    if (std::abs(value - target) < 1.0e-6f) return;
    target = value;
    remaining = std::max(1, samples);
    step = (target - current) / static_cast<float>(remaining);
}
float PedalModDSP::Smoothed::next() noexcept
{
    if (remaining > 0)
    {
        current += step;
        if (--remaining == 0) current = target;
    }
    return current;
}
float PedalModDSP::safe(float value, float low, float high, float fallback) noexcept
{
    return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}

void PedalModDSP::prepare(double sampleRate, int maximumChannels)
{
    sampleRateHz = std::isfinite(sampleRate) && sampleRate >= 8000.0
        ? std::clamp(sampleRate, 8000.0, 384000.0) : 44100.0;
    channelLimit = std::clamp(maximumChannels, 1, 2);
    rampSamples = std::max(1, static_cast<int>(sampleRateHz * 0.02));

    double maxSeconds = 0.06;
    if (effectMode == Mode::delay) maxSeconds = 2.1;
    else if (effectMode == Mode::flanger) maxSeconds = 0.05;
    else if (effectMode == Mode::vibrato) maxSeconds = 0.04;

    const auto length = static_cast<std::size_t>(std::ceil(sampleRateHz * maxSeconds)) + 8u;
    if (effectMode == Mode::delay || effectMode == Mode::flanger || effectMode == Mode::vibrato)
        for (auto& channel : delay) channel.assign(length, 0.0f);
    else
        for (auto& channel : delay) channel.clear();

    rate.reset(effectMode == Mode::ringModulator ? 440.0f : (effectMode == Mode::delay ? 420.0f : 0.8f));
    depth.reset(0.5f);
    wet.reset(0.0f);
    feedback.reset(0.15f);
    tone.reset(0.7f);
    width.reset(0.9f);
    reset();
}

void PedalModDSP::reset() noexcept
{
    for (auto& channel : delay) std::fill(channel.begin(), channel.end(), 0.0f);
    lowPassState = {};
    allpassState = {};
    phaserFeedbackState = {};
    writeIndex = 0;
    phase = 0.0;
}

void PedalModDSP::setParameters(const Parameters& p) noexcept
{
    const float rateFallback = effectMode == Mode::ringModulator ? 440.0f
        : (effectMode == Mode::delay ? 420.0f : 0.8f);
    const float rateLow = effectMode == Mode::ringModulator ? 30.0f
        : (effectMode == Mode::delay ? 80.0f : 0.05f);
    const float rateHigh = effectMode == Mode::ringModulator ? 2000.0f
        : (effectMode == Mode::delay ? 1500.0f : 20.0f);
    rate.set(safe(p.rateHz, rateLow, rateHigh, rateFallback), rampSamples);
    depth.set(safe(p.depth, 0.0f, 1.0f, 0.5f), rampSamples);
    wet.set(p.enabled ? safe(p.mix, 0.0f, 1.0f, 0.35f) : 0.0f, rampSamples);
    feedback.set(safe(p.feedback, 0.0f, 0.75f, 0.15f), rampSamples);
    tone.set(safe(p.tone, 0.0f, 1.0f, 0.7f), rampSamples);
    width.set(safe(p.width, 0.0f, 1.0f, 0.9f), rampSamples);
}

float PedalModDSP::readDelay(int channel, double delaySamples) const noexcept
{
    const auto& buffer = delay[static_cast<std::size_t>(channel)];
    if (buffer.size() < 4u) return 0.0f;
    const auto size = static_cast<int>(buffer.size());
    double position = static_cast<double>(writeIndex) - std::clamp(delaySamples, 1.0, static_cast<double>(size - 3));
    while (position < 0.0) position += static_cast<double>(size);
    const int i0 = static_cast<int>(position) % size;
    const int i1 = (i0 + 1) % size;
    const float fraction = static_cast<float>(position - std::floor(position));
    const float a = buffer[static_cast<std::size_t>(i0)];
    const float b = buffer[static_cast<std::size_t>(i1)];
    return a + (b - a) * fraction;
}
void PedalModDSP::writeDelay(int channel, float value) noexcept
{
    auto& buffer = delay[static_cast<std::size_t>(channel)];
    if (!buffer.empty())
        buffer[static_cast<std::size_t>(writeIndex)] = safe(value, -safePeak, safePeak, 0.0f);
}

void PedalModDSP::processBlock(float* const* channels, int numChannels, int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) return;
    const int count = std::min(numChannels, channelLimit);
    const bool usesDelay = effectMode == Mode::flanger || effectMode == Mode::vibrato
        || effectMode == Mode::delay;
    if (usesDelay && delay[0].empty()) return;

    for (int n = 0; n < numSamples; ++n)
    {
        const float r = rate.next();
        const float d = depth.next();
        const float m = wet.next();
        const float fb = feedback.next();
        const float t = tone.next();
        const float w = width.next();
        const double lfoHz = effectMode == Mode::delay ? 0.0 : static_cast<double>(r);
        const double increment = twoPi * std::clamp(lfoHz, 0.01, 4000.0) / sampleRateHz;
        const float filterAlpha = static_cast<float>(1.0 - std::exp(
            -twoPi * std::min(18000.0, 500.0 + 17500.0 * t) / sampleRateHz));
        // Read both channels' previous filtered returns before either channel
        // is updated, keeping ping-pong feedback symmetric and block-order safe.
        const auto previousLowPassState = lowPassState;

        for (int ch = 0; ch < count; ++ch)
        {
            if (channels[ch] == nullptr) continue;
            const float dry = std::isfinite(channels[ch][n]) ? channels[ch][n] : 0.0f;
            const double stereoPhase = phase + (ch == 1 ? static_cast<double>(w) * 3.141592653589793 : 0.0);
            const float stereoLfo = static_cast<float>(std::sin(stereoPhase));
            float processed = dry;

            switch (effectMode)
            {
                case Mode::phaser:
                {
                    float x = dry + phaserFeedbackState[static_cast<std::size_t>(ch)] * fb;
                    const float sweep = 0.5f + 0.5f * stereoLfo;
                    const float coefficient = 0.12f + 0.76f * sweep * d;
                    for (int stage = 0; stage < 4; ++stage)
                    {
                        auto& state = allpassState[static_cast<std::size_t>(ch)][static_cast<std::size_t>(stage)];
                        const float y = -coefficient * x + state;
                        state = x + coefficient * y;
                        x = std::isfinite(y) ? y : 0.0f;
                    }
                    phaserFeedbackState[static_cast<std::size_t>(ch)] = std::clamp(x, -4.0f, 4.0f);
                    processed = x;
                    break;
                }
                case Mode::ringModulator:
                {
                    // A width-dependent phase offset gives the carrier a true
                    // stereo image instead of duplicating a mono ring-mod tone.
                    const float carrier = static_cast<float>(std::sin(stereoPhase));
                    processed = dry * ((1.0f - d) + d * carrier);
                    break;
                }
                case Mode::flanger:
                {
                    const double delayMs = 1.5 + 3.5 * (0.5 + 0.5 * stereoLfo) * d;
                    const float delayed = readDelay(ch, delayMs * sampleRateHz * 0.001);
                    lowPassState[static_cast<std::size_t>(ch)] += filterAlpha
                        * (delayed - lowPassState[static_cast<std::size_t>(ch)]);
                    processed = lowPassState[static_cast<std::size_t>(ch)];
                    writeDelay(ch, dry + processed * fb);
                    break;
                }
                case Mode::tremolo:
                {
                    const float gain = 1.0f - d * 0.92f * (0.5f + 0.5f * stereoLfo);
                    processed = dry * gain;
                    break;
                }
                case Mode::vibrato:
                {
                    const double delayMs = 8.0 + 5.0 * (0.5 + 0.5 * stereoLfo) * d;
                    processed = readDelay(ch, delayMs * sampleRateHz * 0.001);
                    writeDelay(ch, dry);
                    break;
                }
                case Mode::delay:
                {
                    const double seconds = static_cast<double>(r) * 0.001;
                    const double stereoScale = 1.0 + (ch == 0 ? -1.0 : 1.0)
                        * 0.20 * static_cast<double>(w * d);
                    const float delayed = readDelay(ch, seconds * stereoScale * sampleRateHz);
                    lowPassState[static_cast<std::size_t>(ch)] += filterAlpha
                        * (delayed - lowPassState[static_cast<std::size_t>(ch)]);
                    processed = lowPassState[static_cast<std::size_t>(ch)];
                    // Depth controls the cross-feedback amount: at zero the
                    // delay is conventional stereo; at full depth it becomes
                    // a pronounced ping-pong return.
                    const float feedbackSource = count > 1
                        ? processed * (1.0f - d)
                            + previousLowPassState[static_cast<std::size_t>(1 - ch)] * d
                        : processed;
                    writeDelay(ch, dry + feedbackSource * fb);
                    break;
                }
            }

            const float output = dry * (1.0f - m) + processed * m;
            channels[ch][n] = std::isfinite(output) ? std::clamp(output, -safePeak, safePeak) : 0.0f;
        }

        if (usesDelay && !delay[0].empty())
        {
            ++writeIndex;
            if (writeIndex >= static_cast<int>(delay[0].size())) writeIndex = 0;
        }
        phase += increment;
        if (phase >= twoPi) phase = std::fmod(phase, twoPi);
    }
    for (int ch = count; ch < numChannels; ++ch)
        if (channels[ch] != nullptr) std::fill_n(channels[ch], numSamples, 0.0f);
}
} // namespace ufx

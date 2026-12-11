#include "CabinetDSP.h"

#include <algorithm>
#include <cmath>

namespace ufx
{
namespace
{
constexpr float safePeak = 12.0f;
constexpr double twoPi = 6.28318530717958647692;

float finiteClamp(float value, float low, float high, float fallback) noexcept
{
    return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}

float finiteOrZero(float value) noexcept
{
    return std::isfinite(value) ? value : 0.0f;
}
}

void CabinetDSP::SmoothedValue::reset(float value) noexcept
{
    current = target = value;
    step = 0.0f;
    remaining = 0;
}

void CabinetDSP::SmoothedValue::setTarget(float value, int samples) noexcept
{
    if (std::abs(value - target) < 1.0e-6f) return;
    target = value;
    remaining = std::max(1, samples);
    step = (target - current) / static_cast<float>(remaining);
}

float CabinetDSP::SmoothedValue::next() noexcept
{
    if (remaining > 0)
    {
        current += step;
        if (--remaining == 0) current = target;
    }
    return current;
}

float CabinetDSP::decibelsToGain(float db) noexcept
{
    return std::pow(10.0f, db * 0.05f);
}

void CabinetDSP::prepare(double sampleRate, int maximumChannels) noexcept
{
    sampleRateHz = std::isfinite(sampleRate) && sampleRate >= 8000.0
        ? std::clamp(sampleRate, 8000.0, 384000.0) : 44100.0;
    channelLimit = std::clamp(maximumChannels, 1, 2);
    rampSamples = std::max(1, static_cast<int>(std::round(sampleRateHz * 0.02)));
    reset();
}

void CabinetDSP::reset() noexcept
{
    driveGain.reset(decibelsToGain(8.0f));
    lowCut.reset(75.0f);
    highCut.reset(std::min(7500.0f, static_cast<float>(sampleRateHz * 0.45)));
    presence.reset(0.45f);
    micBlend.reset(0.35f);
    micPosition.reset(0.5f);
    outputGain.reset(1.0f);
    wetMix.reset(0.0f);
    micAGain.reset(1.0f);
    micBGain.reset(1.0f);
    micAPan.reset(0.35f);
    micBPan.reset(0.65f);
    micAOn.reset(1.0f);
    micBOn.reset(1.0f);
    for (int ch = 0; ch < 2; ++ch)
    {
        previousA[ch] = previousB[ch] = 0.0f;
        highPassA[ch] = highPassB[ch] = 0.0f;
        lowPassA[ch] = lowPassB[ch] = 0.0f;
    }
}

void CabinetDSP::setParameters(const Parameters& p) noexcept
{
    driveGain.setTarget(decibelsToGain(finiteClamp(p.driveDb, 0.0f, 30.0f, 8.0f)), rampSamples);
    const auto safeLowCut = finiteClamp(p.lowCutHz, 20.0f, 250.0f, 75.0f);
    const auto safeHighCut = finiteClamp(p.highCutHz, 1500.0f, 18000.0f, 7500.0f);
    lowCut.setTarget(std::min(safeLowCut, static_cast<float>(sampleRateHz * 0.20)), rampSamples);
    highCut.setTarget(std::min(safeHighCut, static_cast<float>(sampleRateHz * 0.45)), rampSamples);
    presence.setTarget(finiteClamp(p.presence, 0.0f, 1.0f, 0.45f), rampSamples);
    micBlend.setTarget(finiteClamp(p.micBlend, 0.0f, 1.0f, 0.35f), rampSamples);
    micPosition.setTarget(finiteClamp(p.micPosition, 0.0f, 1.0f, 0.5f), rampSamples);
    outputGain.setTarget(decibelsToGain(finiteClamp(p.levelDb, -24.0f, 12.0f, 0.0f)), rampSamples);
    micAGain.setTarget(decibelsToGain(finiteClamp(p.micAGainDb, -24.0f, 12.0f, 0.0f)), rampSamples);
    micBGain.setTarget(decibelsToGain(finiteClamp(p.micBGainDb, -24.0f, 12.0f, 0.0f)), rampSamples);
    micAPan.setTarget(finiteClamp(p.micAPosition, 0.0f, 1.0f, 0.35f), rampSamples);
    micBPan.setTarget(finiteClamp(p.micBPosition, 0.0f, 1.0f, 0.65f), rampSamples);
    micAOn.setTarget(p.micAEnabled ? 1.0f : 0.0f, rampSamples);
    micBOn.setTarget(p.micBEnabled ? 1.0f : 0.0f, rampSamples);
    wetMix.setTarget(p.enabled ? finiteClamp(p.mix, 0.0f, 1.0f, 1.0f) : 0.0f, rampSamples);
}

void CabinetDSP::processBlock(float* const* channels, int numChannels, int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0) return;
    const int count = std::min(numChannels, channelLimit);
    for (int i = 0; i < numSamples; ++i)
    {
        const float drive = driveGain.next();
        const float lowHz = lowCut.next();
        const float highHz = highCut.next();
        const float presenceAmount = presence.next();
        const float blend = micBlend.next();
        const float position = micPosition.next();
        const float level = outputGain.next();
        const float mix = wetMix.next();
        const float micAGainValue = micAGain.next();
        const float micBGainValue = micBGain.next();
        const float micAPositionValue = finiteClamp(micAPan.next() + position - 0.5f, 0.0f, 1.0f, 0.35f);
        const float micBPositionValue = finiteClamp(micBPan.next() + position - 0.5f, 0.0f, 1.0f, 0.65f);
        const float micAEnabledValue = micAOn.next();
        const float micBEnabledValue = micBOn.next();

        const float hpA = static_cast<float>(std::exp(-twoPi * lowHz / sampleRateHz));
        const float hpB = static_cast<float>(std::exp(-twoPi * (lowHz * 1.35f) / sampleRateHz));
        const float lpA = static_cast<float>(1.0 - std::exp(-twoPi * highHz / sampleRateHz));
        const float micBHighCut = std::min(highHz * 1.38f, static_cast<float>(sampleRateHz * 0.45));
        const float lpB = static_cast<float>(1.0 - std::exp(-twoPi * micBHighCut / sampleRateHz));

        for (int ch = 0; ch < count; ++ch)
        {
            if (channels[ch] == nullptr) continue;
            const float dry = finiteOrZero(channels[ch][i]);
            const float driven = std::tanh(dry * drive * 1.7f) / std::max(std::tanh(drive * 0.75f), 1.0e-4f);

            const float aHp = hpA * (highPassA[ch] + driven - previousA[ch]);
            const float bHp = hpB * (highPassB[ch] + driven - previousB[ch]);
            previousA[ch] = driven;
            previousB[ch] = driven;
            highPassA[ch] = finiteOrZero(aHp);
            highPassB[ch] = finiteOrZero(bHp);
            lowPassA[ch] += lpA * (highPassA[ch] - lowPassA[ch]);
            lowPassB[ch] += lpB * (highPassB[ch] - lowPassB[ch]);

            // Mic A is darker/tighter; Mic B is brighter and more forward.
            const float bandA = highPassA[ch] - lowPassA[ch];
            const float bandB = highPassB[ch] - lowPassB[ch];
            const float micA = lowPassA[ch] + bandA * (0.10f + 0.18f * presenceAmount);
            const float micB = lowPassB[ch] + bandB * (0.22f + 0.42f * presenceAmount);
            // Each microphone has its own equal-power stereo position and gain.
            // The legacy MIC POSITION control offsets both placements together.
            const float panA = count > 1
                ? (ch == 0
                    ? std::sqrt(2.0f) * std::cos(micAPositionValue * 1.57079632679f)
                    : std::sqrt(2.0f) * std::sin(micAPositionValue * 1.57079632679f))
                : 1.0f;
            const float panB = count > 1
                ? (ch == 0
                    ? std::sqrt(2.0f) * std::cos(micBPositionValue * 1.57079632679f)
                    : std::sqrt(2.0f) * std::sin(micBPositionValue * 1.57079632679f))
                : 1.0f;
            float weightA = (1.0f - blend) * micAEnabledValue;
            float weightB = blend * micBEnabledValue;
            if (micAEnabledValue > 1.0e-4f && micBEnabledValue <= 1.0e-4f)
                weightA = micAEnabledValue;
            if (micBEnabledValue > 1.0e-4f && micAEnabledValue <= 1.0e-4f)
                weightB = micBEnabledValue;
            const float weightSum = weightA + weightB;
            const float cabinet = weightSum > 1.0e-5f
                ? ((weightA * micA * micAGainValue * panA
                    + weightB * micB * micBGainValue * panB) / weightSum) * level
                : dry;
            const float output = dry + (cabinet - dry) * mix;
            channels[ch][i] = std::isfinite(output)
                ? std::clamp(output, -safePeak, safePeak) : 0.0f;
        }
    }
    for (int ch = count; ch < numChannels; ++ch)
        if (channels[ch] != nullptr) std::fill_n(channels[ch], numSamples, 0.0f);
}
} // namespace ufx

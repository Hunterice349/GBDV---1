#include "CompressorDSP.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ufx
{
namespace
{
constexpr float minimumThresholdDb = -60.0f;
constexpr float maximumThresholdDb = 0.0f;
constexpr float minimumRatio = 1.0f;
constexpr float maximumRatio = 20.0f;
constexpr float minimumAttackMs = 0.1f;
constexpr float maximumAttackMs = 200.0f;
constexpr float minimumReleaseMs = 5.0f;
constexpr float maximumReleaseMs = 1000.0f;
constexpr float minimumKneeDb = 0.0f;
constexpr float maximumKneeDb = 24.0f;
constexpr float minimumMakeupDb = -12.0f;
constexpr float maximumMakeupDb = 24.0f;
constexpr float maximumSafeInput = 64.0f;
constexpr float maximumSafeOutput = 32.0f;

float clampFinite(float value, float low, float high, float fallback) noexcept
{
    return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}

float timeToCoefficient(float milliseconds, double rate) noexcept
{
    const auto seconds = static_cast<double>(milliseconds) * 0.001;
    return static_cast<float>(std::exp(-1.0 / (std::max(seconds, 1.0e-5) * rate)));
}
} // namespace

void CompressorDSP::SmoothedValue::reset(float value) noexcept
{
    current = target = value;
    step = 0.0f;
    remaining = 0;
}

void CompressorDSP::SmoothedValue::setTarget(float value, int samples) noexcept
{
    if (std::abs(value - target) < 1.0e-6f)
        return;
    target = value;
    remaining = std::max(1, samples);
    step = (target - current) / static_cast<float>(remaining);
}

float CompressorDSP::SmoothedValue::next() noexcept
{
    if (remaining > 0)
    {
        current += step;
        if (--remaining == 0)
            current = target;
    }
    return current;
}

float CompressorDSP::finiteOr(float value, float fallback) noexcept
{
    return std::isfinite(value) ? value : fallback;
}

float CompressorDSP::dbToGain(float db) noexcept
{
    return std::pow(10.0f, db * 0.05f);
}

float CompressorDSP::compressionGainDb(float inputDb, float thresholdDb,
                                       float ratioValue, float kneeDb) noexcept
{
    const float safeRatio = std::max(ratioValue, 1.0f);
    const float slope = (1.0f / safeRatio) - 1.0f;
    const float over = inputDb - thresholdDb;

    if (kneeDb > 0.0f)
    {
        const float halfKnee = kneeDb * 0.5f;
        if (over <= -halfKnee)
            return 0.0f;
        if (over < halfKnee)
        {
            const float distance = over + halfKnee;
            return slope * distance * distance / (2.0f * kneeDb);
        }
    }
    else if (over <= 0.0f)
    {
        return 0.0f;
    }

    return slope * over;
}

void CompressorDSP::prepare(double requestedSampleRate, int maximumChannels) noexcept
{
    sampleRate = std::isfinite(requestedSampleRate) && requestedSampleRate >= 8000.0
        ? std::min(requestedSampleRate, 384000.0) : 44100.0;
    channelLimit = std::clamp(maximumChannels, 1, 2);
    smoothingSamples = std::max(1, static_cast<int>(std::round(sampleRate * 0.02)));

    threshold.reset(-18.0f);
    ratio.reset(3.0f);
    attackCoefficient.reset(timeToCoefficient(10.0f, sampleRate));
    releaseCoefficient.reset(timeToCoefficient(100.0f, sampleRate));
    knee.reset(6.0f);
    makeupGain.reset(1.0f);
    wetMix.reset(1.0f);
    reset();
}

void CompressorDSP::reset() noexcept
{
    envelope = 0.0f;
}

void CompressorDSP::setParameters(const Parameters& p) noexcept
{
    const auto thresholdDb = clampFinite(p.thresholdDb, minimumThresholdDb, maximumThresholdDb, -18.0f);
    const auto ratioValue = clampFinite(p.ratio, minimumRatio, maximumRatio, 3.0f);
    const auto attackMs = clampFinite(p.attackMs, minimumAttackMs, maximumAttackMs, 10.0f);
    const auto releaseMs = clampFinite(p.releaseMs, minimumReleaseMs, maximumReleaseMs, 100.0f);
    const auto kneeDb = clampFinite(p.kneeDb, minimumKneeDb, maximumKneeDb, 6.0f);
    const auto makeupDb = clampFinite(p.makeupDb, minimumMakeupDb, maximumMakeupDb, 0.0f);
    const auto mix = clampFinite(p.mix, 0.0f, 1.0f, 1.0f);

    threshold.setTarget(thresholdDb, smoothingSamples);
    ratio.setTarget(ratioValue, smoothingSamples);
    attackCoefficient.setTarget(timeToCoefficient(attackMs, sampleRate), smoothingSamples);
    releaseCoefficient.setTarget(timeToCoefficient(releaseMs, sampleRate), smoothingSamples);
    knee.setTarget(kneeDb, smoothingSamples);
    makeupGain.setTarget(dbToGain(makeupDb), smoothingSamples);
    wetMix.setTarget(p.enabled ? mix : 0.0f, smoothingSamples);
}

void CompressorDSP::processBlock(float* const* channels, int numChannels, int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    const int count = std::min(numChannels, channelLimit);
    for (int sample = 0; sample < numSamples; ++sample)
    {
        float peak = 0.0f;
        for (int channel = 0; channel < count; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;
            const float input = finiteOr(channels[channel][sample], 0.0f);
            channels[channel][sample] = std::clamp(input, -maximumSafeInput, maximumSafeInput);
            peak = std::max(peak, std::abs(channels[channel][sample]));
        }

        const float attack = attackCoefficient.next();
        const float release = releaseCoefficient.next();
        const float coefficient = peak > envelope ? attack : release;
        envelope = coefficient * envelope + (1.0f - coefficient) * peak;
        envelope = std::clamp(finiteOr(envelope, 0.0f), 0.0f, maximumSafeInput);

        const float thresholdDb = threshold.next();
        const float ratioValue = ratio.next();
        const float kneeDb = knee.next();
        const float makeup = makeupGain.next();
        const float mix = wetMix.next();
        const float detectorDb = 20.0f * std::log10(std::max(envelope, 1.0e-6f));
        const float reductionDb = compressionGainDb(detectorDb, thresholdDb, ratioValue, kneeDb);
        const float gain = dbToGain(std::clamp(reductionDb, -60.0f, 0.0f)) * makeup;

        for (int channel = 0; channel < count; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;
            const float dry = channels[channel][sample];
            const float wet = dry * gain;
            const float output = dry + (wet - dry) * mix;
            channels[channel][sample] = std::isfinite(output)
                ? std::clamp(output, -maximumSafeOutput, maximumSafeOutput) : 0.0f;
        }
    }

    for (int channel = count; channel < numChannels; ++channel)
        if (channels[channel] != nullptr)
            std::fill_n(channels[channel], numSamples, 0.0f);
}
} // namespace ufx

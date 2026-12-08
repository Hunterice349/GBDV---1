#include "ChorusDSP.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ufx
{
namespace
{
constexpr double twoPi = 6.28318530717958647692;
constexpr float minimumRateHz = 0.05f;
constexpr float maximumRateHz = 5.0f;
constexpr float minimumDepth = 0.0f;
constexpr float maximumDepth = 1.0f;
constexpr float minimumMix = 0.0f;
constexpr float maximumMix = 1.0f;
constexpr float baseDelaySeconds = 0.012f;
constexpr float maximumModulationSeconds = 0.010f;
constexpr float maximumSafeOutput = 16.0f;
}

void ChorusDSP::SmoothedValue::reset(float value) noexcept
{
    current = value;
    target = value;
    step = 0.0f;
    samplesRemaining = 0;
}

void ChorusDSP::SmoothedValue::setTarget(float value, int rampSamples) noexcept
{
    if (std::abs(value - target) < 1.0e-6f)
        return;

    target = value;
    samplesRemaining = std::max(1, rampSamples);
    step = (target - current) / static_cast<float>(samplesRemaining);
}

float ChorusDSP::SmoothedValue::next() noexcept
{
    if (samplesRemaining > 0)
    {
        current += step;
        --samplesRemaining;
        if (samplesRemaining == 0)
            current = target;
    }
    return current;
}

float ChorusDSP::clampFinite(float value, float low, float high, float fallback) noexcept
{
    return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}

float ChorusDSP::finiteOrZero(float value) noexcept
{
    return std::isfinite(value) ? value : 0.0f;
}

void ChorusDSP::prepare(double sampleRate, int maximumChannels)
{
    currentSampleRate = std::isfinite(sampleRate) && sampleRate >= 8000.0
        ? std::min(sampleRate, 384000.0)
        : 44100.0;
    channelLimit = std::clamp(maximumChannels, 1, 2);
    rampLength = std::max(1, static_cast<int>(std::round(currentSampleRate * 0.02)));

    const auto requiredSize = static_cast<std::size_t>(
        std::ceil(currentSampleRate * 0.06) + 4.0);
    for (auto& buffer : delayBuffers)
        buffer.assign(requiredSize, 0.0f);

    rate.reset(0.8f);
    depth.reset(0.5f);
    wetMix.reset(0.0f);
    reset();
}

void ChorusDSP::reset() noexcept
{
    for (auto& buffer : delayBuffers)
        std::fill(buffer.begin(), buffer.end(), 0.0f);

    writePosition = 0;
    lfoPhase = 0.0;
}

void ChorusDSP::setParameters(const Parameters& parameters) noexcept
{
    const auto safeRate = clampFinite(
        parameters.rateHz, minimumRateHz, maximumRateHz, 0.8f);
    const auto safeDepth = clampFinite(
        parameters.depth, minimumDepth, maximumDepth, 0.5f);
    const auto safeMix = clampFinite(
        parameters.mix, minimumMix, maximumMix, 0.35f);

    rate.setTarget(safeRate, rampLength);
    depth.setTarget(safeDepth, rampLength);
    wetMix.setTarget(parameters.enabled ? safeMix : 0.0f, rampLength);
}

void ChorusDSP::processBlock(
    float* const* channels,
    int numChannels,
    int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    const auto channelsToProcess = std::min(numChannels, channelLimit);
    if (delayBuffers[0].empty())
        return;

    const auto bufferSize = static_cast<int>(delayBuffers[0].size());
    constexpr double rightChannelPhaseOffset = 1.57079632679489661923;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto rateHz = rate.next();
        const auto modulationDepth = depth.next();
        const auto mix = wetMix.next();
        lfoIncrement = twoPi * static_cast<double>(rateHz) / currentSampleRate;

        for (int channel = 0; channel < channelsToProcess; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;

            auto& delay = delayBuffers[channel];
            const auto dry = finiteOrZero(channels[channel][sample]);
            delay[static_cast<std::size_t>(writePosition)] = dry;

            const auto channelPhase = lfoPhase
                + (channel == 1 ? rightChannelPhaseOffset : 0.0);
            const auto modulation = 0.5 + 0.5 * std::sin(channelPhase);
            const auto delaySeconds = static_cast<double>(baseDelaySeconds)
                + static_cast<double>(maximumModulationSeconds * modulationDepth) * modulation;
            const auto delaySamples = delaySeconds * currentSampleRate;

            auto readPosition = static_cast<double>(writePosition) - delaySamples;
            while (readPosition < 0.0)
                readPosition += static_cast<double>(bufferSize);

            const auto index0 = static_cast<int>(readPosition) % bufferSize;
            const auto index1 = (index0 + 1) % bufferSize;
            const auto fraction = static_cast<float>(readPosition - std::floor(readPosition));
            const auto delayed = delay[static_cast<std::size_t>(index0)]
                + (delay[static_cast<std::size_t>(index1)]
                   - delay[static_cast<std::size_t>(index0)]) * fraction;

            const auto output = dry + (finiteOrZero(delayed) - dry) * mix;
            channels[channel][sample] = std::isfinite(output)
                ? std::clamp(output, -maximumSafeOutput, maximumSafeOutput)
                : 0.0f;
        }

        ++writePosition;
        if (writePosition >= bufferSize)
            writePosition = 0;

        lfoPhase += lfoIncrement;
        if (lfoPhase >= twoPi)
            lfoPhase -= twoPi;
    }

    for (int channel = channelsToProcess; channel < numChannels; ++channel)
        if (channels[channel] != nullptr)
            std::fill_n(channels[channel], numSamples, 0.0f);
}
} // namespace ufx

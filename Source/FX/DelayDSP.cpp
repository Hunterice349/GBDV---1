#include "DelayDSP.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ufx
{
namespace
{
constexpr double twoPi = 6.28318530717958647692;
}

void DelayDSP::SmoothedValue::reset(float value) noexcept
{
    current = value;
    target = value;
    step = 0.0f;
    samplesRemaining = 0;
}

void DelayDSP::SmoothedValue::setTarget(float value, int rampSamples) noexcept
{
    if (std::abs(value - target) < 1.0e-6f)
        return;

    target = value;
    samplesRemaining = std::max(1, rampSamples);
    step = (target - current) / static_cast<float>(samplesRemaining);
}

float DelayDSP::SmoothedValue::next() noexcept
{
    if (samplesRemaining > 0)
    {
        current += step;
        if (--samplesRemaining == 0)
            current = target;
    }
    return current;
}

float DelayDSP::clampFinite(float value, float low, float high, float fallback) noexcept
{
    return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}

float DelayDSP::finiteOrZero(float value) noexcept
{
    return std::isfinite(value) ? value : 0.0f;
}

void DelayDSP::prepare(double sampleRate, int maximumChannels)
{
    currentSampleRate = std::isfinite(sampleRate) && sampleRate >= 8000.0
        ? std::min(sampleRate, 192000.0) : 44100.0;
    channelLimit = std::clamp(maximumChannels, 1, 2);
    rampLength = std::max(1, static_cast<int>(std::round(currentSampleRate * 0.02)));

    const auto bufferSize = static_cast<std::size_t>(
        std::ceil(currentSampleRate * static_cast<double>(maximumDelaySeconds))) + 4u;

    for (auto& buffer : delayBuffers)
        buffer.assign(bufferSize, 0.0f);

    reset();

    delayTimeMs.reset(350.0f);
    feedbackAmount.reset(0.35f);
    wetMix.reset(0.0f);
    stereoSpreadAmount.reset(0.35f);

    const auto cutoff = 500.0 * std::pow(36.0, 0.70);
    const auto safeCutoff = std::min(cutoff, currentSampleRate * 0.45);
    const auto coefficient = static_cast<float>(
        1.0 - std::exp(-twoPi * safeCutoff / currentSampleRate));
    toneCoefficient.reset(std::clamp(coefficient, 0.001f, 0.99f));
}

void DelayDSP::reset() noexcept
{
    for (auto& buffer : delayBuffers)
        std::fill(buffer.begin(), buffer.end(), 0.0f);

    writePositions = { 0u, 0u };
    toneStates = { 0.0f, 0.0f };
}

void DelayDSP::setParameters(const Parameters& parameters) noexcept
{
    const auto safeTime = clampFinite(parameters.timeMs, 1.0f, 2000.0f, 350.0f);
    const auto safeFeedback = clampFinite(parameters.feedback, 0.0f, 0.88f, 0.35f);
    const auto safeTone = clampFinite(parameters.tone, 0.0f, 1.0f, 0.70f);
    const auto safeMix = clampFinite(parameters.mix, 0.0f, 1.0f, 0.30f);
    const auto safeSpread = clampFinite(parameters.stereoSpread, 0.0f, 1.0f, 0.35f);

    const auto cutoff = 500.0 * std::pow(36.0, static_cast<double>(safeTone));
    const auto safeCutoff = std::min(cutoff, currentSampleRate * 0.45);
    const auto coefficient = static_cast<float>(
        1.0 - std::exp(-twoPi * safeCutoff / currentSampleRate));

    delayTimeMs.setTarget(safeTime, rampLength);
    feedbackAmount.setTarget(safeFeedback, rampLength);
    toneCoefficient.setTarget(std::clamp(coefficient, 0.001f, 0.99f), rampLength);
    wetMix.setTarget(parameters.enabled ? safeMix : 0.0f, rampLength);
    stereoSpreadAmount.setTarget(safeSpread, rampLength);
}

float DelayDSP::readDelaySample(
    const std::vector<float>& buffer, float delaySamples) const noexcept
{
    if (buffer.size() < 4u)
        return 0.0f;

    const auto size = static_cast<float>(buffer.size());
    const auto safeDelay = std::clamp(delaySamples, 1.0f, size - 2.0f);
    auto readPosition = static_cast<float>(writePositions[0]) - safeDelay;

    while (readPosition < 0.0f)
        readPosition += size;
    while (readPosition >= size)
        readPosition -= size;

    const auto index0 = static_cast<std::size_t>(readPosition);
    const auto index1 = (index0 + 1u) % buffer.size();
    const auto fraction = readPosition - static_cast<float>(index0);
    return buffer[index0] + (buffer[index1] - buffer[index0]) * fraction;
}

void DelayDSP::processBlock(
    float* const* channels, int numChannels, int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    const auto count = std::min(numChannels, channelLimit);
    const auto leftBufferSize = delayBuffers[0].size();
    if (leftBufferSize < 4u)
        return;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto timeMs = delayTimeMs.next();
        const auto feedback = feedbackAmount.next();
        const auto tone = toneCoefficient.next();
        const auto mix = wetMix.next();
        const auto spread = stereoSpreadAmount.next();

        for (int channel = 0; channel < count; ++channel)
        {
            auto* channelData = channels[channel];
            auto& delayBuffer = delayBuffers[static_cast<std::size_t>(channel)];
            if (channelData == nullptr || delayBuffer.size() < 4u)
                continue;

            const auto dry = finiteOrZero(channelData[sample]);
            const auto channelScale = channel == 0
                ? (1.0f - 0.25f * spread)
                : (1.0f + 0.25f * spread);
            const auto delaySamples = static_cast<float>(
                currentSampleRate * 0.001 * static_cast<double>(timeMs * channelScale));

            // Read using this channel's write head. No memory allocation occurs here.
            const auto size = static_cast<float>(delayBuffer.size());
            const auto safeDelay = std::clamp(delaySamples, 1.0f, size - 2.0f);
            auto readPosition = static_cast<float>(
                writePositions[static_cast<std::size_t>(channel)]) - safeDelay;
            while (readPosition < 0.0f)
                readPosition += size;
            while (readPosition >= size)
                readPosition -= size;

            const auto index0 = static_cast<std::size_t>(readPosition);
            const auto index1 = (index0 + 1u) % delayBuffer.size();
            const auto fraction = readPosition - static_cast<float>(index0);
            const auto delayed = delayBuffer[index0]
                + (delayBuffer[index1] - delayBuffer[index0]) * fraction;

            auto& toneState = toneStates[static_cast<std::size_t>(channel)];
            toneState += tone * (delayed - toneState);
            if (!std::isfinite(toneState))
                toneState = 0.0f;

            const auto writeValue = std::clamp(
                dry + toneState * feedback, -maximumSafeSample, maximumSafeSample);
            const auto writeIndex = writePositions[static_cast<std::size_t>(channel)];
            delayBuffer[writeIndex] = std::isfinite(writeValue) ? writeValue : 0.0f;
            writePositions[static_cast<std::size_t>(channel)] = (writeIndex + 1u) % delayBuffer.size();

            const auto output = dry + (delayed - dry) * mix;
            channelData[sample] = std::isfinite(output)
                ? std::clamp(output, -maximumSafeSample, maximumSafeSample) : 0.0f;
        }
    }

    for (int channel = count; channel < numChannels; ++channel)
        if (channels[channel] != nullptr)
            std::fill_n(channels[channel], numSamples, 0.0f);
}
} // namespace ufx

#include "ChorusDSP.h"

#include <algorithm>
#include <cmath>

namespace ufx
{
namespace
{
constexpr double twoPi = 6.28318530717958647692;
constexpr double pi = 3.14159265358979323846;
constexpr float minimumRateHz = 0.05f;
constexpr float maximumRateHz = 5.0f;
constexpr float baseDelaySeconds = 0.020f;
constexpr float maximumModulationSeconds = 0.008f;
constexpr float maximumFeedback = 0.45f;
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
        std::ceil(currentSampleRate * 0.05) + 8.0);
    for (auto& buffer : delayBuffers)
        buffer.assign(requiredSize, 0.0f);

    rate.reset(0.8f);
    depth.reset(0.5f);
    wetMix.reset(0.0f);
    feedback.reset(0.12f);
    tone.reset(0.7f);
    width.reset(0.9f);
    reset();
}

void ChorusDSP::reset() noexcept
{
    for (auto& buffer : delayBuffers)
        std::fill(buffer.begin(), buffer.end(), 0.0f);

    lowPassState[0] = 0.0f;
    lowPassState[1] = 0.0f;
    writePosition = 0;
    lfoPhase = 0.0;
}

void ChorusDSP::setParameters(const Parameters& parameters) noexcept
{
    const auto safeRate = clampFinite(parameters.rateHz, minimumRateHz, maximumRateHz, 0.8f);
    const auto safeDepth = clampFinite(parameters.depth, 0.0f, 1.0f, 0.5f);
    const auto safeMix = clampFinite(parameters.mix, 0.0f, 1.0f, 0.35f);
    const auto safeFeedback = clampFinite(parameters.feedback, 0.0f, maximumFeedback, 0.12f);
    const auto safeTone = clampFinite(parameters.tone, 0.0f, 1.0f, 0.7f);
    const auto safeWidth = clampFinite(parameters.width, 0.0f, 1.0f, 0.9f);

    rate.setTarget(safeRate, rampLength);
    depth.setTarget(safeDepth, rampLength);
    wetMix.setTarget(parameters.enabled ? safeMix : 0.0f, rampLength);
    feedback.setTarget(safeFeedback, rampLength);
    tone.setTarget(safeTone, rampLength);
    width.setTarget(safeWidth, rampLength);
    tremoloMode = parameters.tremoloMode;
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

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto rateHz = rate.next();
        const auto modulationDepth = depth.next();
        const auto mix = wetMix.next();
        const auto feedbackAmount = feedback.next();
        const auto toneAmount = tone.next();
        const auto stereoWidth = width.next();

        lfoIncrement = twoPi * static_cast<double>(rateHz) / currentSampleRate;

        const auto requestedCutoff = 900.0 + 15100.0 * static_cast<double>(toneAmount * toneAmount);
        const auto cutoffHz = std::min(requestedCutoff, currentSampleRate * 0.45);
        const auto filterCoefficient = static_cast<float>(
            1.0 - std::exp(-twoPi * cutoffHz / currentSampleRate));
        const auto rightPhaseOffset = pi * static_cast<double>(stereoWidth);

        for (int channel = 0; channel < channelsToProcess; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;

            auto& delay = delayBuffers[channel];
            const auto dry = finiteOrZero(channels[channel][sample]);
            const auto channelPhase = lfoPhase
                + (channel == 1 ? rightPhaseOffset : 0.0);
            const auto modulation = std::sin(channelPhase);

            if (tremoloMode)
            {
                // AT-03 tremolo uses a triangle LFO. Keep a small dry floor
                // at shallow settings and reach full-depth amplitude pulsing
                // without clicks when the mode or depth is automated.
                const float sineLfo = static_cast<float>(modulation);
                const float triangle = static_cast<float>(
                    (2.0 / static_cast<double>(pi))
                    * std::asin(static_cast<double>(
                        std::clamp(sineLfo, -1.0f, 1.0f))));
                // CTRL morphs the triangle toward a smooth sine waveform.
                const float shapedLfo = triangle * (1.0f - toneAmount)
                    + sineLfo * toneAmount;
                const float tremoloGain = 1.0f
                    - modulationDepth * (0.5f + 0.5f * shapedLfo);
                const float tremoloWet = dry * tremoloGain;
                const float tremoloOutput = dry + (tremoloWet - dry) * mix;
                delay[static_cast<std::size_t>(writePosition)] = dry;
                channels[channel][sample] = std::isfinite(tremoloOutput)
                    ? std::clamp(tremoloOutput, -maximumSafeOutput, maximumSafeOutput)
                    : 0.0f;
                continue;
            }

            const auto delaySeconds = static_cast<double>(baseDelaySeconds)
                + static_cast<double>(maximumModulationSeconds * modulationDepth) * modulation;
            const auto delaySamples = delaySeconds * currentSampleRate;

            auto readPosition = static_cast<double>(writePosition) - delaySamples;
            while (readPosition < 0.0)
                readPosition += static_cast<double>(bufferSize);

            const auto index0 = static_cast<int>(readPosition) % bufferSize;
            const auto index1 = (index0 + 1) % bufferSize;
            const auto indexMinus1 = (index0 + bufferSize - 1) % bufferSize;
            const auto indexPlus2 = (index0 + 2) % bufferSize;
            const auto fraction = static_cast<float>(readPosition - std::floor(readPosition));

            // Four-point Catmull-Rom interpolation keeps the moving delay smoother
            // than linear interpolation, reducing zipper-like high-frequency loss.
            const auto y0 = delay[static_cast<std::size_t>(indexMinus1)];
            const auto y1 = delay[static_cast<std::size_t>(index0)];
            const auto y2 = delay[static_cast<std::size_t>(index1)];
            const auto y3 = delay[static_cast<std::size_t>(indexPlus2)];
            const auto a = -0.5f*y0 + 1.5f*y1 - 1.5f*y2 + 0.5f*y3;
            const auto b = y0 - 2.5f*y1 + 2.0f*y2 - 0.5f*y3;
            const auto cc = -0.5f*y0 + 0.5f*y2;
            const auto delayed = ((a*fraction + b)*fraction + cc)*fraction + y1;

            lowPassState[channel] += filterCoefficient
                * (finiteOrZero(delayed) - lowPassState[channel]);
            const auto wet = finiteOrZero(lowPassState[channel]);

            const auto feedbackSample = std::clamp(wet * feedbackAmount, -4.0f, 4.0f);
            delay[static_cast<std::size_t>(writePosition)] =
                std::clamp(dry + feedbackSample, -8.0f, 8.0f);

            const auto output = dry * (1.0f - mix) + wet * mix;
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

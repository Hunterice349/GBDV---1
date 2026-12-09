#include "OverdriveDSP.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ufx
{
namespace
{
constexpr float minimumDriveDb = 0.0f;
constexpr float maximumDriveDb = 36.0f;
constexpr float minimumTone = 0.0f;
constexpr float maximumTone = 1.0f;
constexpr float minimumLevelDb = -24.0f;
constexpr float maximumLevelDb = 12.0f;
constexpr float minimumMix = 0.0f;
constexpr float maximumMix = 1.0f;
constexpr float dcBlockFrequencyHz = 10.0f;
constexpr float maximumSafeOutput = 16.0f;

float clampFinite(float value, float low, float high, float fallback) noexcept
{
    if (!std::isfinite(value))
        return fallback;
    return std::clamp(value, low, high);
}
} // namespace

void OverdriveDSP::SmoothedValue::reset(float value) noexcept
{
    current = value;
    target = value;
    step = 0.0f;
    samplesRemaining = 0;
}

void OverdriveDSP::SmoothedValue::setTarget(float value, int rampSamples) noexcept
{
    if (std::abs(value - target) < 1.0e-6f)
        return;

    target = value;
    samplesRemaining = std::max(1, rampSamples);
    step = (target - current) / static_cast<float>(samplesRemaining);
}

float OverdriveDSP::SmoothedValue::next() noexcept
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

float OverdriveDSP::finiteOrZero(float value) noexcept
{
    return std::isfinite(value) ? value : 0.0f;
}

float OverdriveDSP::decibelsToGain(float decibels) noexcept
{
    return std::pow(10.0f, decibels * 0.05f);
}

void OverdriveDSP::prepare(double sampleRate, int maximumChannels) noexcept
{
    currentSampleRate = std::isfinite(sampleRate) && sampleRate >= 8000.0
        ? std::min(sampleRate, 384000.0)
        : 44100.0;

    channelLimit = std::clamp(maximumChannels, 1, 2);
    rampLength = std::max(1, static_cast<int>(std::round(currentSampleRate * 0.02)));

    const auto dcCoefficient = std::exp(
        -2.0 * 3.14159265358979323846 * static_cast<double>(dcBlockFrequencyHz)
        / currentSampleRate);
    dcBlockCoefficient = static_cast<float>(dcCoefficient);

    // Keep the one-pole tone filter below Nyquist at every supported rate.
    const auto defaultToneCutoff = std::min(
        700.0f * std::pow(20.0f, 0.65f),
        static_cast<float>(currentSampleRate * 0.45));
    const auto defaultToneCoefficient = static_cast<float>(
        1.0 - std::exp(-2.0 * 3.14159265358979323846
                       * static_cast<double>(defaultToneCutoff) / currentSampleRate));

    driveGain.reset(decibelsToGain(12.0f));
    toneCoefficient.reset(defaultToneCoefficient);
    outputGain.reset(1.0f);
    wetMix.reset(1.0f);
    reset();
}

void OverdriveDSP::reset() noexcept
{
    for (int channel = 0; channel < 2; ++channel)
    {
        previousInput[channel] = 0.0f;
        previousToneInput[channel] = 0.0f;
        previousHighPassOutput[channel] = 0.0f;
        toneState[channel] = 0.0f;
    }
}

void OverdriveDSP::setParameters(const Parameters& parameters) noexcept
{
    const auto driveDb = clampFinite(
        parameters.driveDb, minimumDriveDb, maximumDriveDb, 12.0f);
    const auto tone = clampFinite(
        parameters.tone, minimumTone, maximumTone, 0.65f);
    const auto levelDb = clampFinite(
        parameters.levelDb, minimumLevelDb, maximumLevelDb, 0.0f);
    const auto mix = clampFinite(
        parameters.mix, minimumMix, maximumMix, 1.0f);

    const auto driveLinear = decibelsToGain(driveDb);
    const auto toneCutoff = std::min(
        700.0f * std::pow(20.0f, tone),
        static_cast<float>(currentSampleRate * 0.45));
    const auto toneAlpha = static_cast<float>(
        1.0 - std::exp(-2.0 * 3.14159265358979323846
                       * static_cast<double>(toneCutoff) / currentSampleRate));

    driveGain.setTarget(driveLinear, rampLength);
    toneCoefficient.setTarget(std::clamp(toneAlpha, 0.0f, 1.0f), rampLength);
    outputGain.setTarget(decibelsToGain(levelDb), rampLength);
    wetMix.setTarget(parameters.enabled ? mix : 0.0f, rampLength);
}

void OverdriveDSP::processBlock(
    float* const* channels,
    int numChannels,
    int numSamples) noexcept
{
    if (channels == nullptr || numSamples <= 0 || numChannels <= 0)
        return;

    const auto channelsToProcess = std::min(numChannels, channelLimit);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto drive = driveGain.next();
        const auto toneAlpha = toneCoefficient.next();
        const auto level = outputGain.next();
        const auto mix = wetMix.next();
        const auto normalisation = std::max(std::tanh(drive), 1.0e-4f);

        for (int channel = 0; channel < channelsToProcess; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;

            const auto dry = finiteOrZero(channels[channel][sample]);
            // Evaluate the nonlinear curve at the previous and current input
            // samples, then interpolate between them without allocating memory.
            // This smooths the sample-to-sample transition but is not true oversampling.
            const auto previous = finiteOrZero(previousInput[channel]);
            const auto shapedA = std::tanh(previous * drive) / normalisation;
            const auto shapedB = std::tanh(dry * drive) / normalisation;
            previousInput[channel] = dry;
            const auto shaped = 0.5f * (shapedA + shapedB);

            toneState[channel] += toneAlpha * (shaped - toneState[channel]);

            const auto highPass = toneState[channel] - previousToneInput[channel]
                + dcBlockCoefficient * previousHighPassOutput[channel];

            previousToneInput[channel] = toneState[channel];
            previousHighPassOutput[channel] = finiteOrZero(highPass);

            const auto wet = previousHighPassOutput[channel] * level;
            const auto output = dry + (wet - dry) * mix;

            channels[channel][sample] = std::isfinite(output)
                ? std::clamp(output, -maximumSafeOutput, maximumSafeOutput)
                : 0.0f;
        }
    }

    // If a caller supplies more channels than this processor supports, silence
    // them rather than leaving potentially stale output data in the buffer.
    for (int channel = channelsToProcess; channel < numChannels; ++channel)
        if (channels[channel] != nullptr)
            std::fill_n(channels[channel], numSamples, 0.0f);
}
} // namespace ufx

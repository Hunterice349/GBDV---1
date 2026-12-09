#include "FuzzDSP.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ufx
{
namespace
{
constexpr float minimumDriveDb = 0.0f;
constexpr float maximumDriveDb = 48.0f;
constexpr float minimumTone = 0.0f;
constexpr float maximumTone = 1.0f;
constexpr float minimumLevelDb = -24.0f;
constexpr float maximumLevelDb = 12.0f;
constexpr float minimumMix = 0.0f;
constexpr float maximumMix = 1.0f;
constexpr float dcBlockFrequencyHz = 12.0f;
constexpr float maximumSafeOutput = 16.0f;

float clampFinite(float value, float low, float high, float fallback) noexcept
{
    if (!std::isfinite(value))
        return fallback;

    return std::clamp(value, low, high);
}

float finiteOrZero(float value) noexcept
{
    return std::isfinite(value) ? value : 0.0f;
}
} // namespace

void FuzzDSP::SmoothedValue::reset(float value) noexcept
{
    current = value;
    target = value;
    step = 0.0f;
    samplesRemaining = 0;
}

void FuzzDSP::SmoothedValue::setTarget(float value, int rampSamples) noexcept
{
    if (std::abs(value - target) < 1.0e-6f)
        return;

    target = value;
    samplesRemaining = std::max(1, rampSamples);
    step = (target - current) / static_cast<float>(samplesRemaining);
}

float FuzzDSP::SmoothedValue::next() noexcept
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

float FuzzDSP::decibelsToGain(float decibels) noexcept
{
    return std::pow(10.0f, decibels * 0.05f);
}

void FuzzDSP::prepare(double sampleRate, int maximumChannels) noexcept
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

    driveGain.reset(decibelsToGain(24.0f));
    const auto initialCutoff = 500.0 * std::pow(24.0, 0.55);
    const auto initialAlpha = 1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * initialCutoff / currentSampleRate);
    toneCoefficient.reset(static_cast<float>(std::clamp(initialAlpha, 0.0, 1.0)));
    outputGain.reset(1.0f);
    wetMix.reset(0.0f);
    reset();
}

void FuzzDSP::reset() noexcept
{
    for (int channel = 0; channel < 2; ++channel)
    {
        previousInput[channel] = 0.0f;
        toneState[channel] = 0.0f;
        previousToneInput[channel] = 0.0f;
        previousHighPassOutput[channel] = 0.0f;
    }
}

void FuzzDSP::setParameters(const Parameters& parameters) noexcept
{
    const auto driveDb = clampFinite(
        parameters.driveDb, minimumDriveDb, maximumDriveDb, 24.0f);
    const auto tone = clampFinite(
        parameters.tone, minimumTone, maximumTone, 0.55f);
    const auto levelDb = clampFinite(
        parameters.levelDb, minimumLevelDb, maximumLevelDb, 0.0f);
    const auto mix = clampFinite(
        parameters.mix, minimumMix, maximumMix, 1.0f);

    const auto driveLinear = decibelsToGain(driveDb);
    const auto toneCutoff = std::min(
        500.0 * std::pow(24.0, static_cast<double>(tone)),
        currentSampleRate * 0.45);
    const auto toneAlpha = 1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * toneCutoff / currentSampleRate);

    driveGain.setTarget(driveLinear, rampLength);
    toneCoefficient.setTarget(
        static_cast<float>(std::clamp(toneAlpha, 0.0, 1.0)), rampLength);
    outputGain.setTarget(decibelsToGain(levelDb), rampLength);
    wetMix.setTarget(parameters.enabled ? mix : 0.0f, rampLength);
}

void FuzzDSP::processBlock(
    float* const* channels,
    int numChannels,
    int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    const auto channelsToProcess = std::min(numChannels, channelLimit);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto drive = driveGain.next();
        const auto toneAlpha = toneCoefficient.next();
        const auto level = outputGain.next();
        const auto mix = wetMix.next();
        // A compensated asymmetric transfer adds the even harmonics that make
        // fuzz distinct from the smoother, symmetric overdrive stage.
        constexpr float asymmetry = 0.22f;
        constexpr float bias = 0.12f;
        const auto biasCompensation = asymmetry * std::tanh(bias * 2.6f);
        const auto positiveReference = (1.0f - asymmetry) * std::tanh(drive * 1.8f)
            + asymmetry * std::tanh((drive + bias) * 2.6f) - biasCompensation;
        const auto normalisation = std::max(positiveReference, 1.0e-4f);

        for (int channel = 0; channel < channelsToProcess; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;

            const auto dry = finiteOrZero(channels[channel][sample]);
            // Evaluate the waveshaper at the previous and current input samples.
            // This is a lightweight two-point interpolation, not true oversampling.
            const auto previous = finiteOrZero(previousInput[channel]);
            const auto shape = [drive, biasCompensation](float input) noexcept
            {
                const auto driven = input * drive;
                return 0.78f * std::tanh(driven * 1.8f)
                    + 0.22f * std::tanh((driven + 0.12f) * 2.6f)
                    - biasCompensation;
            };
            const auto shapedA = shape(previous) / normalisation;
            const auto shapedB = shape(dry) / normalisation;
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

    for (int channel = channelsToProcess; channel < numChannels; ++channel)
        if (channels[channel] != nullptr)
            std::fill_n(channels[channel], numSamples, 0.0f);
}
} // namespace ufx

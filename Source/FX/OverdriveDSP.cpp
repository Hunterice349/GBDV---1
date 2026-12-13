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
    bassGain.reset(1.0f);
    midGain.reset(1.0f);
    trebleGain.reset(1.0f);
    boostGain.reset(1.0f);
    bodyGain.reset(1.0f);
    presenceGain.reset(1.0f);
    midBandLowCoefficient.reset(static_cast<float>(1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * (900.0 / 1.41421356) / currentSampleRate)));
    midBandCoefficient.reset(static_cast<float>(1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * (900.0 * 1.41421356) / currentSampleRate)));
    gateAmount.reset(0.0f);
    lowBandCoefficient = static_cast<float>(1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * 180.0 / currentSampleRate));
    postHighPassCoefficient = static_cast<float>(1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * 3000.0 / currentSampleRate));
    bodyLowCoefficient = static_cast<float>(1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * 140.0 / currentSampleRate));
    bodyHighCoefficient = static_cast<float>(1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * 420.0 / currentSampleRate));
    presenceLowCoefficient = static_cast<float>(1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * 2200.0 / currentSampleRate));
    presenceHighCoefficient = static_cast<float>(1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * 6200.0 / currentSampleRate));
    gateAttackCoefficient = static_cast<float>(1.0 - std::exp(-1.0 / (currentSampleRate * 0.005)));
    gateReleaseCoefficient = static_cast<float>(1.0 - std::exp(-1.0 / (currentSampleRate * 0.120)));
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
        preMidLowState[channel] = 0.0f;
        preMidHighState[channel] = 0.0f;
        lowBandState[channel] = 0.0f;
        postHighState[channel] = 0.0f;
        bodyLowState[channel] = bodyHighState[channel] = 0.0f;
        presenceLowState[channel] = presenceHighState[channel] = 0.0f;
        gateEnvelope[channel] = 0.0f;
        gateGain[channel] = 1.0f;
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

    const auto bass = clampFinite(parameters.bassDb, -12.0f, 12.0f, 0.0f);
    const auto mid = clampFinite(parameters.midDb, -12.0f, 12.0f, 0.0f);
    const auto treble = clampFinite(parameters.trebleDb, -12.0f, 12.0f, 0.0f);
    const auto body = clampFinite(parameters.bodyDb, -12.0f, 12.0f, 0.0f);
    const auto presence = clampFinite(parameters.presenceDb, -12.0f, 12.0f, 0.0f);
    const auto boost = clampFinite(parameters.boostDb, 0.0f, 18.0f, 0.0f);
    const auto midFrequency = clampFinite(parameters.midFrequencyHz, 200.0f, 2500.0f, 900.0f);
    const auto gate = clampFinite(parameters.gate, 0.0f, 100.0f, 0.0f) * 0.01f;
    boostEnabledState = parameters.boostEnabled;
    boostPreState = parameters.boostPre;
    constexpr float octaveWidth = 1.41421356f;
    const auto midLowCutoff = std::max(20.0f, midFrequency / octaveWidth);
    const auto midHighCutoff = std::min(static_cast<float>(currentSampleRate * 0.45),
                                        midFrequency * octaveWidth);
    const auto midLowAlpha = static_cast<float>(1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * midLowCutoff / currentSampleRate));
    const auto midAlpha = static_cast<float>(1.0 - std::exp(
        -2.0 * 3.14159265358979323846 * midHighCutoff / currentSampleRate));
    bassGain.setTarget(decibelsToGain(bass), rampLength);
    midGain.setTarget(decibelsToGain(mid), rampLength);
    trebleGain.setTarget(decibelsToGain(treble), rampLength);
    bodyGain.setTarget(decibelsToGain(body), rampLength);
    presenceGain.setTarget(decibelsToGain(presence), rampLength);
    boostGain.setTarget(decibelsToGain(parameters.boostEnabled ? boost : 0.0f), rampLength);
    midBandLowCoefficient.setTarget(std::clamp(midLowAlpha, 0.0f, 1.0f), rampLength);
    midBandCoefficient.setTarget(std::clamp(midAlpha, 0.0f, 1.0f), rampLength);
    gateAmount.setTarget(gate, rampLength);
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
        const auto bass = bassGain.next();
        const auto mid = midGain.next();
        const auto treble = trebleGain.next();
        const auto body = bodyGain.next();
        const auto presence = presenceGain.next();
        const auto boost = boostGain.next();
        const auto midAlpha = midBandCoefficient.next();
        const auto midLowAlpha = midBandLowCoefficient.next();
        const auto gate = gateAmount.next();
        const auto normalisation = std::max(std::tanh(drive), 1.0e-4f);

        for (int channel = 0; channel < channelsToProcess; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;

            const auto dry = finiteOrZero(channels[channel][sample]);
            // Two-times midpoint evaluation of the nonlinear stage. The
            // interpolated half-step is processed before the current sample,
            // reducing abrupt sample-to-sample changes without audio-thread
            // allocation. This is a lightweight 2x approximation, not a
            // claim of a fully band-limited oversampling filter.
            // The sweepable mid band shapes the signal before clipping.
            const float preBoost = boostEnabledState && boostPreState ? boost : 1.0f;
            const float postClipBoost = boostEnabledState && !boostPreState ? boost : 1.0f;
            const float preBoosted = dry * preBoost;
            preMidLowState[channel] += midLowAlpha * (preBoosted - preMidLowState[channel]);
            preMidHighState[channel] += midAlpha * (preBoosted - preMidHighState[channel]);
            const float midBand = preMidHighState[channel] - preMidLowState[channel];
            const float preShaped = preBoosted + midBand * (mid - 1.0f);

            const auto previous = finiteOrZero(previousInput[channel]);
            const auto midpoint = 0.5f * (previous + preShaped);
            const auto shapedMid = std::tanh(midpoint * drive) / normalisation;
            const auto shapedCurrent = std::tanh(preShaped * drive) / normalisation;
            previousInput[channel] = preShaped;
            const auto shaped = 0.5f * (shapedMid + shapedCurrent);

            toneState[channel] += toneAlpha * (shaped - toneState[channel]);
            const auto highPass = toneState[channel] - previousToneInput[channel]
                + dcBlockCoefficient * previousHighPassOutput[channel];
            previousToneInput[channel] = toneState[channel];
            previousHighPassOutput[channel] = finiteOrZero(highPass);

            // Post-clipping boost and tone shelves shape the wet branch before MIX.
            const float boostedWet = previousHighPassOutput[channel] * postClipBoost;
            lowBandState[channel] += lowBandCoefficient * (boostedWet - lowBandState[channel]);
            postHighState[channel] += postHighPassCoefficient * (boostedWet - postHighState[channel]);
            const float lowBand = lowBandState[channel];
            const float highBand = boostedWet - postHighState[channel];

            // Dedicated broad Body and Presence bands sit between the main
            // Bass/Treble shelves. All filter states are per-channel and
            // sample-rate aware; gains are smoothed above to avoid zipper noise.
            bodyLowState[channel] += bodyLowCoefficient
                * (boostedWet - bodyLowState[channel]);
            bodyHighState[channel] += bodyHighCoefficient
                * (boostedWet - bodyHighState[channel]);
            presenceLowState[channel] += presenceLowCoefficient
                * (boostedWet - presenceLowState[channel]);
            presenceHighState[channel] += presenceHighCoefficient
                * (boostedWet - presenceHighState[channel]);
            const float bodyBand = bodyLowState[channel] - bodyHighState[channel];
            const float presenceBand = presenceHighState[channel] - presenceLowState[channel];

            const float equalisedWet = boostedWet + lowBand * (bass - 1.0f)
                + highBand * (treble - 1.0f)
                + bodyBand * (body - 1.0f)
                + presenceBand * (presence - 1.0f);

            const float magnitude = std::abs(dry);
            const float envCoefficient = magnitude > gateEnvelope[channel]
                ? gateAttackCoefficient : gateReleaseCoefficient;
            gateEnvelope[channel] += envCoefficient * (magnitude - gateEnvelope[channel]);
            const float gateThreshold = 0.0005f + gate * 0.055f;
            const float gateTarget = gate <= 0.001f || gateEnvelope[channel] >= gateThreshold
                ? 1.0f : 0.045f;
            const float gateCoefficient = gateTarget > gateGain[channel]
                ? gateAttackCoefficient : gateReleaseCoefficient;
            gateGain[channel] += gateCoefficient * (gateTarget - gateGain[channel]);

            const auto processedWet = equalisedWet * gateGain[channel] * level;
            const auto output = dry + (processedWet - dry) * mix;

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

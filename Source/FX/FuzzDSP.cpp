#include "FuzzDSP.h"

#include <algorithm>
#include <cmath>

namespace ufx
{
namespace
{
constexpr double twoPi = 6.28318530717958647692;
constexpr float maximumDriveDb = 48.0f;
constexpr float minimumLevelDb = -24.0f;
constexpr float maximumLevelDb = 12.0f;

float clampFinite(float value, float low, float high, float fallback) noexcept
{
    return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}
}

void FuzzDSP::SmoothedValue::reset(float value) noexcept
{
    current = target = value;
    step = 0.0f;
    samplesRemaining = 0;
}

void FuzzDSP::SmoothedValue::setTarget(float value, int samples) noexcept
{
    if (std::abs(value - target) < 1.0e-6f)
        return;

    target = value;
    samplesRemaining = std::max(1, samples);
    step = (target - current) / static_cast<float>(samplesRemaining);
}

float FuzzDSP::SmoothedValue::next() noexcept
{
    if (samplesRemaining > 0)
    {
        current += step;
        if (--samplesRemaining == 0)
            current = target;
    }
    return current;
}

float FuzzDSP::decibelsToGain(float db) noexcept
{
    return std::pow(10.0f, db * 0.05f);
}

float FuzzDSP::finiteOrZero(float value) noexcept
{
    return std::isfinite(value) ? value : 0.0f;
}

float FuzzDSP::highPass(float input, float previousInput, float previousOutput, float coefficient) noexcept
{
    return input - previousInput + coefficient * previousOutput;
}

float FuzzDSP::transistorStage(float input, float gain, float bias,
                               float positiveKnee, float negativeKnee) noexcept
{
    const float junctionDrive = std::clamp(input * gain + bias, -10.0f, 10.0f);
    const float positive = std::tanh(std::max(0.0f, junctionDrive) * positiveKnee);
    const float negative = std::tanh(std::min(0.0f, junctionDrive) * negativeKnee);
    const float biasReference = std::tanh(std::max(0.0f, bias) * positiveKnee)
                              + std::tanh(std::min(0.0f, bias) * negativeKnee);
    return std::clamp(positive + negative - biasReference, -1.5f, 1.5f);
}

float FuzzDSP::processModel(float input, ModelState& state, const ModelSpec& spec,
                            float fuzz, float lowPassCoefficient) noexcept
{
    const float coupled = highPass(input, state.previousInput, state.inputHighPass,
                                    inputHighPassCoefficient);
    state.previousInput = input;
    state.inputHighPass = finiteOrZero(coupled);

    state.inputLowPass += lowPassCoefficient * (state.inputHighPass - state.inputLowPass);
    const float loadedInput = state.inputLowPass;

    const float magnitude = std::abs(loadedInput);
    const float envelopeCoefficient = magnitude > state.envelope
        ? envelopeAttack : (spec.leakage > 0.0f ? envelopeReleaseGermanium : envelopeReleaseSilicon);
    state.envelope += envelopeCoefficient * (magnitude - state.envelope);
    const float supplyFactor = std::clamp(1.0f - state.envelope * spec.supplySag, 0.72f, 1.0f);

    // Fuzz Face Q2 emitter bypass: more FUZZ raises Q2 gain and reduces local feedback.
    const float feedbackAmount = spec.feedback * (1.0f - 0.78f * fuzz);
    const float stageOneInput = loadedInput - state.feedback * feedbackAmount;
    const float stageOne = transistorStage(stageOneInput,
        spec.q1Gain * (0.78f + 0.22f * supplyFactor),
        spec.q1Bias + spec.leakage, spec.positiveKnee, spec.negativeKnee);
    const float interstage = highPass(stageOne, state.previousStageOne,
                                      state.interstageHighPass, interstageHighPassCoefficient);
    state.previousStageOne = stageOne;
    state.interstageHighPass = finiteOrZero(interstage);

    const float q2Gain = spec.q2Gain * (0.72f + 0.28f * supplyFactor) * (0.62f + 0.72f * fuzz);
    const float stageTwo = transistorStage(state.interstageHighPass, q2Gain,
        spec.q2Bias, spec.positiveKnee * 0.92f, spec.negativeKnee * 1.08f);

    state.feedback += 0.025f * (stageTwo - state.feedback);
    const float output = highPass(stageTwo, state.previousOutput, state.outputHighPass,
                                  outputHighPassCoefficient);
    state.previousOutput = stageTwo;
    state.outputHighPass = finiteOrZero(output);
    return std::clamp(state.outputHighPass * 0.82f, -2.0f, 2.0f);
}

void FuzzDSP::prepare(double sampleRate, int maximumChannels) noexcept
{
    currentSampleRate = std::isfinite(sampleRate) && sampleRate >= 8000.0
        ? std::min(sampleRate, 384000.0) : 44100.0;
    channelLimit = std::clamp(maximumChannels, 1, 2);
    rampLength = std::max(1, static_cast<int>(std::round(currentSampleRate * 0.02)));

    inputHighPassCoefficient = static_cast<float>(std::exp(-twoPi * 7.0 / currentSampleRate));
    interstageHighPassCoefficient = static_cast<float>(std::exp(-twoPi * 18.0 / currentSampleRate));
    outputHighPassCoefficient = static_cast<float>(std::exp(-twoPi * 9.0 / currentSampleRate));
    germaniumInputLowPass = static_cast<float>(1.0 - std::exp(-twoPi * 7200.0 / currentSampleRate));
    siliconInputLowPass = static_cast<float>(1.0 - std::exp(-twoPi * 9000.0 / currentSampleRate));
    envelopeAttack = static_cast<float>(1.0 - std::exp(-1.0 / (currentSampleRate * 0.004)));
    envelopeReleaseGermanium = static_cast<float>(1.0 - std::exp(-1.0 / (currentSampleRate * 0.085)));
    envelopeReleaseSilicon = static_cast<float>(1.0 - std::exp(-1.0 / (currentSampleRate * 0.025)));

    fuzzAmount.reset(0.5f);
    outputGain.reset(1.0f);
    wetMix.reset(0.0f);
    siliconBlend.reset(0.0f);
    reset();
}

void FuzzDSP::reset() noexcept
{
    for (int channel = 0; channel < 2; ++channel)
    {
        germaniumState[channel] = {};
        siliconState[channel] = {};
    }
}

void FuzzDSP::setParameters(const Parameters& parameters) noexcept
{
    const float fuzz = clampFinite(parameters.driveDb, 0.0f, maximumDriveDb, 24.0f)
                     / maximumDriveDb;
    const float level = clampFinite(parameters.levelDb, minimumLevelDb, maximumLevelDb, 0.0f);
    const float mix = clampFinite(parameters.mix, 0.0f, 1.0f, 1.0f);

    fuzzAmount.setTarget(fuzz, rampLength);
    outputGain.setTarget(decibelsToGain(level), rampLength);
    wetMix.setTarget(parameters.enabled ? mix : 0.0f, rampLength);
    siliconBlend.setTarget(parameters.transistorModel == TransistorModel::silicon ? 1.0f : 0.0f,
                           rampLength);
}

void FuzzDSP::processBlock(float* const* channels, int numChannels, int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    const int count = std::min(numChannels, channelLimit);
    const ModelSpec germanium {
        2.35f, 5.2f, 0.035f, -0.025f, 0.76f, 0.94f,
        0.42f, 0.018f, 0.19f, 7200.0f
    };
    const ModelSpec silicon {
        2.85f, 6.4f, 0.075f, -0.055f, 1.02f, 1.16f,
        0.34f, 0.002f, 0.075f, 9000.0f
    };

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float fuzz = fuzzAmount.next();
        const float level = outputGain.next();
        const float mix = wetMix.next();
        const float siliconAmount = siliconBlend.next();

        for (int channel = 0; channel < count; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;

            const float dry = finiteOrZero(channels[channel][sample]);
            const float germaniumOut = processModel(dry, germaniumState[channel], germanium,
                                                     fuzz, germaniumInputLowPass);
            const float siliconOut = processModel(dry, siliconState[channel], silicon,
                                                   fuzz, siliconInputLowPass);
            const float wet = (germaniumOut + (siliconOut - germaniumOut) * siliconAmount)
                            * level;
            const float output = dry + (wet - dry) * mix;
            channels[channel][sample] = std::isfinite(output)
                ? std::clamp(output, -16.0f, 16.0f) : 0.0f;
        }
    }

    for (int channel = count; channel < numChannels; ++channel)
        if (channels[channel] != nullptr)
            std::fill_n(channels[channel], numSamples, 0.0f);
}
} // namespace ufx

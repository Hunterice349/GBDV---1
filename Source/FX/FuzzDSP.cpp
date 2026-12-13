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
constexpr double internalOversampling = 2.0;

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

float FuzzDSP::highPass(float input, float previousInput, float previousOutput,
                        float coefficient) noexcept
{
    return input - previousInput + coefficient * previousOutput;
}

// A bounded, asymmetric junction approximation. The unequal positive and
// negative knees model transistor bias and collector clipping without a hard
// discontinuity; the small even-order term gives the two transistor types
// different harmonic fingerprints.
float FuzzDSP::transistorStage(float input, float gain, float bias,
                               float positiveKnee, float negativeKnee) noexcept
{
    const float junctionDrive = std::clamp(input * gain + bias, -12.0f, 12.0f);
    const float positive = std::tanh(std::max(0.0f, junctionDrive) * positiveKnee);
    const float negative = std::tanh(std::min(0.0f, junctionDrive) * negativeKnee);
    const float biasReference = std::tanh(std::max(0.0f, bias) * positiveKnee)
                              + std::tanh(std::min(0.0f, bias) * negativeKnee);
    const float balanced = positive + negative - biasReference;
    const float evenOrder = 0.075f * balanced * std::abs(balanced)
                          * (bias >= 0.0f ? 1.0f : -1.0f);
    return std::clamp(balanced + evenOrder, -1.55f, 1.55f);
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
        ? envelopeAttack : (spec.leakage > 0.0f
            ? envelopeReleaseGermanium : envelopeReleaseSilicon);
    state.envelope += envelopeCoefficient * (magnitude - state.envelope);
    const float supplyFactor = std::clamp(1.0f - state.envelope * spec.supplySag,
                                          0.68f, 1.0f);

    // Fuzz Face style: Q1 is the input/guitar-volume-sensitive stage; Q2 is
    // the heavily loaded common-emitter gain stage. More FUZZ increases Q2
    // gain and reduces local negative feedback.
    const float feedbackAmount = spec.feedback * (1.0f - 0.78f * fuzz);
    const float stageOneInput = loadedInput - state.feedback * feedbackAmount;
    const float q1Gain = spec.q1Gain * (0.84f + 0.16f * supplyFactor);
    const float stageOne = transistorStage(stageOneInput, q1Gain,
        spec.q1Bias + spec.leakage, spec.positiveKnee, spec.negativeKnee);

    const float interstage = highPass(stageOne, state.previousStageOne,
                                      state.interstageHighPass, interstageHighPassCoefficient);
    state.previousStageOne = stageOne;
    state.interstageHighPass = finiteOrZero(interstage);

    const float q2Gain = spec.q2Gain * (0.74f + 0.26f * supplyFactor)
                       * (0.24f + 1.95f * fuzz);
    const float stageTwo = transistorStage(state.interstageHighPass, q2Gain,
        spec.q2Bias, spec.positiveKnee * 1.04f, spec.negativeKnee * 1.10f);

    // The collector/emitter loading feeds a small amount of the second stage
    // back into the first. This also makes pick attack and guitar-volume
    // changes alter the clipping texture rather than only the output level.
    state.feedback += 0.035f * (stageTwo - state.feedback);
    const float output = highPass(stageTwo, state.previousOutput, state.outputHighPass,
                                  outputHighPassCoefficient);
    state.previousOutput = stageTwo;
    state.outputHighPass = finiteOrZero(output);
    // Calibrate the transistor-stage output against the dry input. The FUZZ
    // control changes clipping density, not an uncontrolled 10-15 dB boost;
    // the dedicated VOLUME control remains responsible for make-up gain.
    const float outputCalibration = 0.72f - 0.36f * fuzz;
    return std::clamp(state.outputHighPass * outputCalibration, -1.5f, 1.5f);
}

float FuzzDSP::processBigMuff(float input, BigMuffState& state,
                               float fuzz, float tone) noexcept
{
    // Big Muff-inspired four-stage topology: input coupling, cascaded
    // high-gain clipping stages, a passive-style low/high tone blend, and
    // output recovery. Component values are calibrated approximations;
    // this is not a claim of a measured, component-for-component clone.
    const float coupled = highPass(input, state.previousInput, state.inputHighPass,
                                   inputHighPassCoefficient);
    state.previousInput = input;
    state.inputHighPass = finiteOrZero(coupled);

    const float sustain = std::clamp(fuzz, 0.0f, 1.0f);
    const float firstStage = std::tanh(state.inputHighPass * (2.4f + 11.0f * sustain));
    const float secondStage = std::tanh(firstStage * (2.8f + 17.0f * sustain));
    const float thirdStage = std::tanh(secondStage * (1.7f + 8.0f * sustain));

    state.toneLowPass += bigMuffToneCoefficient * (thirdStage - state.toneLowPass);
    const float lowPath = state.toneLowPass;
    const float highPath = thirdStage - lowPath;
    const float tonePosition = std::clamp(tone, 0.0f, 1.0f);
    const float toneBlend = lowPath * (1.0f - tonePosition) + highPath * tonePosition;
    const float midScoop = 0.72f + 0.28f * std::abs(2.0f * tonePosition - 1.0f);
    const float recovered = std::tanh(toneBlend * 1.45f) * midScoop;
    return std::clamp(recovered * (0.78f - 0.12f * sustain), -1.5f, 1.5f);
}

void FuzzDSP::prepare(double sampleRate, int maximumChannels) noexcept
{
    currentSampleRate = std::isfinite(sampleRate) && sampleRate >= 8000.0
        ? std::min(sampleRate, 384000.0) : 44100.0;
    channelLimit = std::clamp(maximumChannels, 1, 2);
    rampLength = std::max(1, static_cast<int>(std::round(currentSampleRate * 0.02)));

    // The nonlinear transistor stages run at 2x with linear midpoint
    // interpolation and a two-point reconstruction average.
    const double internalRate = currentSampleRate * internalOversampling;
    inputHighPassCoefficient = static_cast<float>(std::exp(-twoPi * 12.0 / internalRate));
    interstageHighPassCoefficient = static_cast<float>(std::exp(-twoPi * 24.0 / internalRate));
    outputHighPassCoefficient = static_cast<float>(std::exp(-twoPi * 14.0 / internalRate));
    germaniumInputLowPass = static_cast<float>(1.0 - std::exp(-twoPi * 6800.0 / internalRate));
    siliconInputLowPass = static_cast<float>(1.0 - std::exp(-twoPi * 8800.0 / internalRate));
    bigMuffToneCoefficient = static_cast<float>(1.0 - std::exp(-twoPi * 650.0 / internalRate));
    envelopeAttack = static_cast<float>(1.0 - std::exp(-1.0 / (internalRate * 0.0035)));
    envelopeReleaseGermanium = static_cast<float>(1.0 - std::exp(-1.0 / (internalRate * 0.095)));
    envelopeReleaseSilicon = static_cast<float>(1.0 - std::exp(-1.0 / (internalRate * 0.028)));

    fuzzAmount.reset(0.5f);
    outputGain.reset(1.0f);
    wetMix.reset(0.0f);
    siliconBlend.reset(0.0f);
    bigMuffBlend.reset(0.0f);
    bigMuffTone.reset(0.55f);
    reset();
}

void FuzzDSP::reset() noexcept
{
    for (int channel = 0; channel < 2; ++channel)
    {
        germaniumState[channel] = {};
        siliconState[channel] = {};
        bigMuffState[channel] = {};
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
    bigMuffBlend.setTarget(parameters.circuitModel == CircuitModel::bigMuff ? 1.0f : 0.0f,
                           rampLength);
    bigMuffTone.setTarget(clampFinite(parameters.tone, 0.0f, 1.0f, 0.55f), rampLength);
}

void FuzzDSP::processBlock(float* const* channels, int numChannels, int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    const int count = std::min(numChannels, channelLimit);
    const ModelSpec germanium {
        2.10f, 7.80f, 0.065f, -0.045f, 0.94f, 1.30f,
        0.48f, 0.025f, 0.30f, 6800.0f
    };
    const ModelSpec silicon {
        2.40f, 9.20f, 0.095f, -0.085f, 1.42f, 1.16f,
        0.31f, 0.003f, 0.085f, 8800.0f
    };

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float fuzz = fuzzAmount.next();
        const float level = outputGain.next();
        const float mix = wetMix.next();
        const float siliconAmount = siliconBlend.next();
        const float bigMuffAmount = bigMuffBlend.next();
        const float tone = bigMuffTone.next();

        for (int channel = 0; channel < count; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;

            const float dry = finiteOrZero(channels[channel][sample]);
            auto& geState = germaniumState[channel];
            auto& siState = siliconState[channel];
            auto& muffState = bigMuffState[channel];

            const float geMid = 0.5f * (geState.oversampleInput + dry);
            const float siMid = 0.5f * (siState.oversampleInput + dry);
            const float geFirst = processModel(geMid, geState, germanium,
                                                fuzz, germaniumInputLowPass);
            const float geSecond = processModel(dry, geState, germanium,
                                                 fuzz, germaniumInputLowPass);
            const float siFirst = processModel(siMid, siState, silicon,
                                                fuzz, siliconInputLowPass);
            const float siSecond = processModel(dry, siState, silicon,
                                                 fuzz, siliconInputLowPass);
            const float muffMid = 0.5f * (muffState.oversampleInput + dry);
            const float muffFirst = processBigMuff(muffMid, muffState, fuzz, tone);
            const float muffSecond = processBigMuff(dry, muffState, fuzz, tone);
            geState.oversampleInput = dry;
            siState.oversampleInput = dry;
            muffState.oversampleInput = dry;

            const float germaniumOut = 0.5f * (geFirst + geSecond);
            const float siliconOut = 0.5f * (siFirst + siSecond);
            const float fuzzFaceOut = germaniumOut + (siliconOut - germaniumOut) * siliconAmount;
            const float bigMuffOut = 0.5f * (muffFirst + muffSecond);
            const float circuitOut = fuzzFaceOut + (bigMuffOut - fuzzFaceOut) * bigMuffAmount;
            const float wet = circuitOut * level;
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

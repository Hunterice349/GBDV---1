#include "ChorusDSP.h"

#include <algorithm>
#include <cmath>

namespace ufx
{
namespace
{
constexpr double twoPi = 6.28318530717958647692;
constexpr double pi = 3.14159265358979323846;
constexpr float maximumFeedback = 0.45f;
constexpr float maximumSafeOutput = 16.0f;
}

void ChorusDSP::SmoothedValue::reset(float value) noexcept
{
    current = target = value;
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
        if (--samplesRemaining == 0)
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
        ? std::clamp(sampleRate, 8000.0, 384000.0) : 44100.0;
    channelLimit = std::clamp(maximumChannels, 1, 2);
    rampLength = std::max(1, static_cast<int>(std::round(currentSampleRate * 0.02)));

    // One preallocated 50 ms line covers chorus, flanger and vibrato modes.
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
    lowPassState[0] = lowPassState[1] = 0.0f;
    allpassState = {};
    phaserFeedbackState[0] = phaserFeedbackState[1] = 0.0f;
    envelopeState[0] = envelopeState[1] = 0.0f;
    wahLowState[0] = wahLowState[1] = 0.0f;
    wahBandState[0] = wahBandState[1] = 0.0f;
    heldSamples[0] = heldSamples[1] = 0.0f;
    writePosition = 0;
    lfoPhase = 0.0;
    lfoIncrement = 0.0;
    sampleHoldPhase = 0.0;
}

void ChorusDSP::setParameters(const Parameters& p) noexcept
{
    rate.setTarget(clampFinite(p.rateHz, 0.05f, 20.0f, 0.8f), rampLength);
    depth.setTarget(clampFinite(p.depth, 0.0f, 1.0f, 0.5f), rampLength);
    wetMix.setTarget(p.enabled ? clampFinite(p.mix, 0.0f, 1.0f, 0.35f) : 0.0f, rampLength);
    feedback.setTarget(clampFinite(p.feedback, 0.0f, maximumFeedback, 0.12f), rampLength);
    tone.setTarget(clampFinite(p.tone, 0.0f, 1.0f, 0.7f), rampLength);
    width.setTarget(clampFinite(p.width, 0.0f, 1.0f, 0.9f), rampLength);

    const int requestedMode = static_cast<int>(p.mode);
    currentMode = p.tremoloMode ? Mode::tremolo
        : (requestedMode >= static_cast<int>(Mode::chorus)
           && requestedMode <= static_cast<int>(Mode::loBit)
            ? p.mode : Mode::chorus);
}

void ChorusDSP::processBlock(float* const* channels, int numChannels, int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    const int channelsToProcess = std::min(numChannels, channelLimit);
    if (delayBuffers[0].empty())
        return;

    const int bufferSize = static_cast<int>(delayBuffers[0].size());
    const bool usesDelay = currentMode == Mode::chorus || currentMode == Mode::flanger
        || currentMode == Mode::vibrato;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float rateHz = rate.next();
        const float modulationDepth = depth.next();
        const float mix = wetMix.next();
        const float feedbackAmount = feedback.next();
        const float toneAmount = tone.next();
        const float stereoWidth = width.next();
        lfoIncrement = twoPi * static_cast<double>(rateHz) / currentSampleRate;

        const float drySamples[2] {
            channelsToProcess > 0 && channels[0] != nullptr ? finiteOrZero(channels[0][sample]) : 0.0f,
            channelsToProcess > 1 && channels[1] != nullptr ? finiteOrZero(channels[1][sample]) : 0.0f
        };

        // Lo-Bit's sample-rate reducer is clocked once per frame so stereo
        // channels hold together rather than drifting independently.
        bool captureHeldSample = false;
        if (currentMode == Mode::loBit)
        {
            const double holdRate = std::min(22000.0,
                currentSampleRate * (0.05 + 0.90 * (1.0 - modulationDepth)));
            sampleHoldPhase += holdRate / currentSampleRate;
            if (sampleHoldPhase >= 1.0)
            {
                sampleHoldPhase -= 1.0;
                captureHeldSample = true;
            }
        }

        for (int channel = 0; channel < channelsToProcess; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;

            const float dry = drySamples[channel];
            const double channelPhase = lfoPhase
                + (channel == 1 ? static_cast<double>(stereoWidth) * pi : 0.0);
            const float sineLfo = static_cast<float>(std::sin(channelPhase));
            const float triangleLfo = static_cast<float>(
                (2.0 / pi) * std::asin(static_cast<double>(std::clamp(sineLfo, -1.0f, 1.0f))));
            const float sweep = 0.5f + 0.5f * sineLfo;
            float processed = dry;

            const auto readDelay = [this, channel, bufferSize](double delaySamples) noexcept
            {
                const auto& line = delayBuffers[channel];
                const double safeDelay = std::clamp(delaySamples, 1.0,
                    static_cast<double>(bufferSize - 3));
                double position = static_cast<double>(writePosition) - safeDelay;
                while (position < 0.0) position += static_cast<double>(bufferSize);
                const int i0 = static_cast<int>(position) % bufferSize;
                const int i1 = (i0 + 1) % bufferSize;
                const int im1 = (i0 + bufferSize - 1) % bufferSize;
                const int i2 = (i0 + 2) % bufferSize;
                const float f = static_cast<float>(position - std::floor(position));
                const float y0 = line[static_cast<std::size_t>(im1)];
                const float y1 = line[static_cast<std::size_t>(i0)];
                const float y2 = line[static_cast<std::size_t>(i1)];
                const float y3 = line[static_cast<std::size_t>(i2)];
                const float a = -0.5f*y0 + 1.5f*y1 - 1.5f*y2 + 0.5f*y3;
                const float b = y0 - 2.5f*y1 + 2.0f*y2 - 0.5f*y3;
                const float c = -0.5f*y0 + 0.5f*y2;
                return finiteOrZero(((a*f + b)*f + c)*f + y1);
            };

            const auto runAllpass = [this, channel](int stage, float input, float coefficient) noexcept
            {
                auto& state = allpassState[static_cast<std::size_t>(channel)][static_cast<std::size_t>(stage)];
                const float output = -coefficient * input + state;
                state = input + coefficient * finiteOrZero(output);
                if (!std::isfinite(state)) state = 0.0f;
                return finiteOrZero(output);
            };

            switch (currentMode)
            {
                case Mode::chorus:
                {
                    const double delaySeconds = 0.020
                        + 0.008 * static_cast<double>(modulationDepth) * sineLfo;
                    const float delayed = readDelay(delaySeconds * currentSampleRate);
                    const float cutoff = std::min(18000.0f,
                        900.0f + 15100.0f * toneAmount * toneAmount);
                    const float alpha = static_cast<float>(1.0
                        - std::exp(-twoPi * std::min(cutoff, static_cast<float>(currentSampleRate * 0.45))
                            / currentSampleRate));
                    lowPassState[channel] += alpha * (delayed - lowPassState[channel]);
                    processed = finiteOrZero(lowPassState[channel]);
                    delayBuffers[channel][static_cast<std::size_t>(writePosition)] =
                        std::clamp(dry + processed * feedbackAmount, -8.0f, 8.0f);
                    break;
                }
                case Mode::tremolo:
                {
                    const float shaped = triangleLfo * (1.0f - toneAmount) + sineLfo * toneAmount;
                    const float gain = 1.0f - modulationDepth * (0.5f + 0.5f * shaped);
                    processed = dry * gain;
                    break;
                }
                case Mode::flanger:
                {
                    const double delayMs = 0.7 + 4.3 * static_cast<double>(sweep * modulationDepth);
                    const float delayed = readDelay(delayMs * currentSampleRate * 0.001);
                    const float cutoff = 700.0f + 15000.0f * toneAmount;
                    const float alpha = static_cast<float>(1.0
                        - std::exp(-twoPi * std::min(cutoff, static_cast<float>(currentSampleRate * 0.45))
                            / currentSampleRate));
                    lowPassState[channel] += alpha * (delayed - lowPassState[channel]);
                    processed = finiteOrZero(lowPassState[channel]);
                    delayBuffers[channel][static_cast<std::size_t>(writePosition)] =
                        std::clamp(dry + processed * feedbackAmount, -8.0f, 8.0f);
                    break;
                }
                case Mode::phaser:
                case Mode::phase:
                case Mode::liquid:
                {
                    const int stages = currentMode == Mode::phase ? 2
                        : (currentMode == Mode::liquid ? 6 : 4);
                    float x = dry + phaserFeedbackState[channel] * feedbackAmount;
                    for (int stage = 0; stage < stages; ++stage)
                    {
                        const float stageSweep = std::clamp(
                            sweep + 0.12f * static_cast<float>(stage), 0.0f, 1.0f);
                        const float coefficient = currentMode == Mode::phase
                            ? 0.18f + 0.68f * stageSweep * modulationDepth
                            : 0.10f + 0.78f * stageSweep * modulationDepth;
                        x = runAllpass(stage, x, coefficient);
                    }
                    phaserFeedbackState[channel] = std::clamp(x, -4.0f, 4.0f);
                    processed = x;
                    if (currentMode == Mode::liquid)
                        processed = dry * (1.0f - 0.25f * modulationDepth)
                            + x * (0.25f * modulationDepth);
                    break;
                }
                case Mode::vibrato:
                {
                    const double delayMs = 6.0 + 8.0 * static_cast<double>(sweep * modulationDepth);
                    processed = readDelay(delayMs * currentSampleRate * 0.001);
                    delayBuffers[channel][static_cast<std::size_t>(writePosition)] = dry;
                    break;
                }
                case Mode::autoWah:
                {
                    const float magnitude = std::abs(dry);
                    const float envelopeCoefficient = magnitude > envelopeState[channel]
                        ? 0.012f : 0.0015f;
                    envelopeState[channel] += envelopeCoefficient
                        * (magnitude - envelopeState[channel]);
                    const float cutoff = std::clamp(
                        250.0f + 1750.0f * toneAmount
                            + 2600.0f * envelopeState[channel] * modulationDepth,
                        180.0f, std::min(5000.0f, static_cast<float>(currentSampleRate * 0.40)));
                    const float f = 2.0f * std::sin(static_cast<float>(pi)
                        * cutoff / static_cast<float>(currentSampleRate));
                    const float damping = 1.75f - 0.65f * modulationDepth;
                    const float high = dry - wahLowState[channel] - damping * wahBandState[channel];
                    wahBandState[channel] += f * high;
                    wahLowState[channel] += f * wahBandState[channel];
                    wahBandState[channel] = std::clamp(finiteOrZero(wahBandState[channel]), -8.0f, 8.0f);
                    wahLowState[channel] = std::clamp(finiteOrZero(wahLowState[channel]), -8.0f, 8.0f);
                    processed = wahLowState[channel];
                    break;
                }
                case Mode::slowRing:
                {
                    const float carrier = sineLfo;
                    processed = dry * ((1.0f - modulationDepth) + modulationDepth * carrier);
                    break;
                }
                case Mode::loBit:
                {
                    if (captureHeldSample)
                        heldSamples[channel] = dry;
                    const float bits = 4.0f + 12.0f * toneAmount;
                    const float quantisationLevels = std::exp2(bits - 1.0f);
                    processed = std::round(heldSamples[channel] * quantisationLevels)
                        / quantisationLevels;
                    break;
                }
            }

            const float output = dry * (1.0f - mix) + processed * mix;
            channels[channel][sample] = std::isfinite(output)
                ? std::clamp(output, -maximumSafeOutput, maximumSafeOutput) : 0.0f;
        }

        if (usesDelay)
        {
            ++writePosition;
            if (writePosition >= bufferSize) writePosition = 0;
        }
        lfoPhase += lfoIncrement;
        if (lfoPhase >= twoPi) lfoPhase = std::fmod(lfoPhase, twoPi);
    }

    for (int channel = channelsToProcess; channel < numChannels; ++channel)
        if (channels[channel] != nullptr)
            std::fill_n(channels[channel], numSamples, 0.0f);
}
} // namespace ufx

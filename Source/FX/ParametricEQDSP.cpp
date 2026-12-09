#include "ParametricEQDSP.h"

#include <algorithm>
#include <cmath>

namespace ufx
{
namespace
{
constexpr double pi = 3.14159265358979323846;
constexpr float maximumInternal = 32.0f;
constexpr float maximumOutput = 16.0f;

float dbToGain(float db) noexcept
{
    return std::pow(10.0f, db / 20.0f);
}
}

ParametricEQDSP::Coefficients ParametricEQDSP::normalise(
    double b0, double b1, double b2, double a0, double a1, double a2) noexcept
{
    if (!std::isfinite(a0) || std::abs(a0) < 1.0e-12)
        return {};
    const double inverse = 1.0 / a0;
    Coefficients result;
    result.b0 = static_cast<float>(b0 * inverse);
    result.b1 = static_cast<float>(b1 * inverse);
    result.b2 = static_cast<float>(b2 * inverse);
    result.a1 = static_cast<float>(a1 * inverse);
    result.a2 = static_cast<float>(a2 * inverse);
    if (!std::isfinite(result.b0) || !std::isfinite(result.b1)
        || !std::isfinite(result.b2) || !std::isfinite(result.a1)
        || !std::isfinite(result.a2))
        return {};
    return result;
}

ParametricEQDSP::Coefficients ParametricEQDSP::interpolate(
    const Coefficients& from, const Coefficients& to, float amount) noexcept
{
    const auto blend = [amount](float a, float b) noexcept
    {
        return a + (b - a) * amount;
    };
    Coefficients result;
    result.b0 = blend(from.b0, to.b0);
    result.b1 = blend(from.b1, to.b1);
    result.b2 = blend(from.b2, to.b2);
    result.a1 = blend(from.a1, to.a1);
    result.a2 = blend(from.a2, to.a2);
    return result;
}

void ParametricEQDSP::SmoothedValue::reset(float value) noexcept
{
    current = target = value;
    step = 0.0f;
    remaining = 0;
}

void ParametricEQDSP::SmoothedValue::setTarget(float value, int samples) noexcept
{
    if (std::abs(value - target) < 1.0e-6f)
        return;
    target = value;
    remaining = std::max(1, samples);
    step = (target - current) / static_cast<float>(remaining);
}

float ParametricEQDSP::SmoothedValue::next() noexcept
{
    if (remaining > 0)
    {
        current += step;
        if (--remaining == 0)
            current = target;
    }
    return current;
}

float ParametricEQDSP::BiquadState::process(float input,
                                             const Coefficients& c) noexcept
{
    const float output = c.b0 * input + z1;
    const float nextZ1 = c.b1 * input - c.a1 * output + z2;
    const float nextZ2 = c.b2 * input - c.a2 * output;
    if (!std::isfinite(output) || !std::isfinite(nextZ1) || !std::isfinite(nextZ2))
    {
        reset();
        return 0.0f;
    }
    z1 = std::clamp(nextZ1, -maximumInternal, maximumInternal);
    z2 = std::clamp(nextZ2, -maximumInternal, maximumInternal);
    return std::clamp(output, -maximumInternal, maximumInternal);
}

float ParametricEQDSP::finiteClamp(float value, float low, float high,
                                   float fallback) noexcept
{
    return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}

ParametricEQDSP::Coefficients ParametricEQDSP::makeLowShelf(
    double sampleRate, float frequency, float gainDb) noexcept
{
    const double a = std::pow(10.0, static_cast<double>(gainDb) / 40.0);
    const double w0 = 2.0 * pi * static_cast<double>(frequency) / sampleRate;
    const double cosine = std::cos(w0), sine = std::sin(w0);
    const double alpha = sine * 0.7071067811865476;
    const double root = 2.0 * std::sqrt(a) * alpha;
    const double b0 = a * ((a + 1.0) - (a - 1.0) * cosine + root);
    const double b1 = 2.0 * a * ((a - 1.0) - (a + 1.0) * cosine);
    const double b2 = a * ((a + 1.0) - (a - 1.0) * cosine - root);
    const double a0 = (a + 1.0) + (a - 1.0) * cosine + root;
    const double a1 = -2.0 * ((a - 1.0) + (a + 1.0) * cosine);
    const double a2 = (a + 1.0) + (a - 1.0) * cosine - root;
    return normalise(b0, b1, b2, a0, a1, a2);
}

ParametricEQDSP::Coefficients ParametricEQDSP::makePeak(
    double sampleRate, float frequency, float q, float gainDb) noexcept
{
    const double a = std::pow(10.0, static_cast<double>(gainDb) / 40.0);
    const double w0 = 2.0 * pi * static_cast<double>(frequency) / sampleRate;
    const double cosine = std::cos(w0), sine = std::sin(w0);
    const double alpha = sine / (2.0 * static_cast<double>(q));
    return normalise(1.0 + alpha * a, -2.0 * cosine, 1.0 - alpha * a,
                     1.0 + alpha / a, -2.0 * cosine, 1.0 - alpha / a);
}

ParametricEQDSP::Coefficients ParametricEQDSP::makeHighShelf(
    double sampleRate, float frequency, float gainDb) noexcept
{
    const double a = std::pow(10.0, static_cast<double>(gainDb) / 40.0);
    const double w0 = 2.0 * pi * static_cast<double>(frequency) / sampleRate;
    const double cosine = std::cos(w0), sine = std::sin(w0);
    const double alpha = sine * 0.7071067811865476;
    const double root = 2.0 * std::sqrt(a) * alpha;
    const double b0 = a * ((a + 1.0) + (a - 1.0) * cosine + root);
    const double b1 = -2.0 * a * ((a - 1.0) + (a + 1.0) * cosine);
    const double b2 = a * ((a + 1.0) + (a - 1.0) * cosine - root);
    const double a0 = (a + 1.0) - (a - 1.0) * cosine + root;
    const double a1 = 2.0 * ((a - 1.0) - (a + 1.0) * cosine);
    const double a2 = (a + 1.0) - (a - 1.0) * cosine - root;
    return normalise(b0, b1, b2, a0, a1, a2);
}

void ParametricEQDSP::prepare(double sampleRate, int maximumChannels) noexcept
{
    sampleRateHz = std::isfinite(sampleRate) && sampleRate >= 8000.0
        ? std::clamp(sampleRate, 8000.0, 384000.0) : 44100.0;
    channelLimit = std::clamp(maximumChannels, 1, 2);
    rampSamples = std::max(1, static_cast<int>(sampleRateHz * 0.02));
    lowGain.reset(0.0f);
    midGain.reset(0.0f);
    midFrequency.reset(1000.0f);
    midQ.reset(0.9f);
    highGain.reset(0.0f);
    outputGain.reset(1.0f);
    wetMix.reset(0.0f);

    for (auto& coefficients : activeCoefficients)
        coefficients = {};
    for (auto& coefficients : coefficientStart)
        coefficients = {};
    for (auto& coefficients : coefficientTarget)
        coefficients = {};
    coefficientRampPosition = coefficientUpdateSamples;
    reset();
}

void ParametricEQDSP::reset() noexcept
{
    for (auto& channel : states)
        for (auto& filter : channel)
            filter.reset();
}

void ParametricEQDSP::setParameters(const Parameters& p) noexcept
{
    lowGain.setTarget(finiteClamp(p.lowShelfDb, -18.0f, 18.0f, 0.0f), rampSamples);
    midGain.setTarget(finiteClamp(p.midGainDb, -18.0f, 18.0f, 0.0f), rampSamples);
    midFrequency.setTarget(finiteClamp(p.midFrequencyHz, 40.0f, 16000.0f, 1000.0f), rampSamples);
    midQ.setTarget(finiteClamp(p.midQ, 0.25f, 4.0f, 0.9f), rampSamples);
    highGain.setTarget(finiteClamp(p.highShelfDb, -18.0f, 18.0f, 0.0f), rampSamples);
    outputGain.setTarget(dbToGain(finiteClamp(p.outputDb, -18.0f, 18.0f, 0.0f)), rampSamples);
    wetMix.setTarget(p.enabled ? finiteClamp(p.mix, 0.0f, 1.0f, 1.0f) : 0.0f,
                     rampSamples);
}

void ParametricEQDSP::processBlock(float* const* channels, int numChannels,
                                   int numSamples) noexcept
{
    if (channels == nullptr || numChannels <= 0 || numSamples <= 0)
        return;

    const int count = std::min(numChannels, channelLimit);
    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float lowDb = lowGain.next();
        const float midDb = midGain.next();
        const float midHz = midFrequency.next();
        const float q = midQ.next();
        const float highDb = highGain.next();
        const float outGain = outputGain.next();
        const float mix = wetMix.next();

        // Trigonometric coefficient design is intentionally rate-limited.
        // Coefficients are interpolated sample-by-sample between updates to
        // keep automation smooth without running pow/sin/cos for every sample.
        if (coefficientRampPosition >= coefficientUpdateSamples)
        {
            coefficientStart = activeCoefficients;
            const float lowHz = std::min(180.0f, static_cast<float>(sampleRateHz * 0.20));
            const float highHz = std::min(6500.0f, static_cast<float>(sampleRateHz * 0.40));
            const float safeMidHz = std::clamp(midHz, 40.0f,
                static_cast<float>(sampleRateHz * 0.44));
            coefficientTarget[0] = makeLowShelf(sampleRateHz, lowHz, lowDb);
            coefficientTarget[1] = makePeak(sampleRateHz, safeMidHz, q, midDb);
            coefficientTarget[2] = makeHighShelf(sampleRateHz, highHz, highDb);
            coefficientRampPosition = 0;
        }

        const float coefficientAmount =
            static_cast<float>(coefficientRampPosition + 1)
            / static_cast<float>(coefficientUpdateSamples);
        for (std::size_t filter = 0; filter < activeCoefficients.size(); ++filter)
            activeCoefficients[filter] = interpolate(
                coefficientStart[filter], coefficientTarget[filter], coefficientAmount);
        ++coefficientRampPosition;

        for (int channel = 0; channel < count; ++channel)
        {
            if (channels[channel] == nullptr)
                continue;
            const float dry = std::isfinite(channels[channel][sample])
                ? std::clamp(channels[channel][sample], -maximumInternal, maximumInternal)
                : 0.0f;
            float processed = states[static_cast<std::size_t>(channel)][0].process(
                dry, activeCoefficients[0]);
            processed = states[static_cast<std::size_t>(channel)][1].process(
                processed, activeCoefficients[1]);
            processed = states[static_cast<std::size_t>(channel)][2].process(
                processed, activeCoefficients[2]);
            processed *= outGain;
            const float output = dry * (1.0f - mix) + processed * mix;
            channels[channel][sample] = std::isfinite(output)
                ? std::clamp(output, -maximumOutput, maximumOutput) : 0.0f;
        }
    }

    for (int channel = count; channel < numChannels; ++channel)
        if (channels[channel] != nullptr)
            std::fill_n(channels[channel], numSamples, 0.0f);
}
} // namespace ufx

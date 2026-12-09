#pragma once

#include <array>

namespace ufx
{
class ParametricEQDSP final
{
public:
    struct Parameters
    {
        float lowShelfDb = 0.0f;
        float midGainDb = 0.0f;
        float midFrequencyHz = 1000.0f;
        float midQ = 0.9f;
        float highShelfDb = 0.0f;
        float outputDb = 0.0f;
        float mix = 1.0f;
        bool enabled = false;
    };

    void prepare(double sampleRate, int maximumChannels) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& parameters) noexcept;
    void processBlock(float* const* channels, int numChannels, int numSamples) noexcept;

private:
    struct SmoothedValue
    {
        float current = 0.0f;
        float target = 0.0f;
        float step = 0.0f;
        int remaining = 0;

        void reset(float value) noexcept;
        void setTarget(float value, int rampSamples) noexcept;
        float next() noexcept;
    };

    struct Coefficients
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
    };

    struct BiquadState
    {
        float z1 = 0.0f;
        float z2 = 0.0f;
        void reset() noexcept { z1 = z2 = 0.0f; }
        float process(float input, const Coefficients& coefficients) noexcept;
    };

    static float finiteClamp(float value, float low, float high, float fallback) noexcept;
    static Coefficients normalise(double b0, double b1, double b2,
                                  double a0, double a1, double a2) noexcept;
    static Coefficients makeLowShelf(double sampleRate, float frequency, float gainDb) noexcept;
    static Coefficients makePeak(double sampleRate, float frequency, float q, float gainDb) noexcept;
    static Coefficients makeHighShelf(double sampleRate, float frequency, float gainDb) noexcept;
    static Coefficients interpolate(const Coefficients& from, const Coefficients& to,
                                    float amount) noexcept;

    static constexpr int coefficientUpdateSamples = 16;
    double sampleRateHz = 44100.0;
    int channelLimit = 2;
    int rampSamples = 882;
    int coefficientRampPosition = coefficientUpdateSamples;
    std::array<std::array<BiquadState, 3>, 2> states {};
    std::array<Coefficients, 3> activeCoefficients {};
    std::array<Coefficients, 3> coefficientStart {};
    std::array<Coefficients, 3> coefficientTarget {};

    SmoothedValue lowGain, midGain, midFrequency, midQ, highGain, outputGain, wetMix;
};
} // namespace ufx

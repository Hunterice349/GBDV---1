#pragma once

#include <array>
#include <vector>

namespace ufx
{
class DelayDSP final
{
public:
    struct Parameters
    {
        float timeMs = 350.0f;
        float feedback = 0.35f;
        float tone = 0.70f;
        float mix = 0.30f;
        float stereoSpread = 0.35f;
        bool enabled = false;
    };

    void prepare(double sampleRate, int maximumChannels);
    void reset() noexcept;
    void setParameters(const Parameters& parameters) noexcept;
    void processBlock(float* const* channels, int numChannels, int numSamples) noexcept;

private:
    struct SmoothedValue
    {
        float current = 0.0f;
        float target = 0.0f;
        float step = 0.0f;
        int samplesRemaining = 0;

        void reset(float value) noexcept;
        void setTarget(float value, int rampSamples) noexcept;
        float next() noexcept;
    };

    static float clampFinite(float value, float low, float high, float fallback) noexcept;
    static float finiteOrZero(float value) noexcept;
    float readDelaySample(const std::vector<float>& buffer, float delaySamples) const noexcept;

    static constexpr float maximumDelaySeconds = 2.0f;
    static constexpr float maximumSafeSample = 16.0f;

    double currentSampleRate = 44100.0;
    int channelLimit = 2;
    int rampLength = 882;
    std::array<std::vector<float>, 2> delayBuffers;
    std::array<std::size_t, 2> writePositions { 0, 0 };
    std::array<float, 2> toneStates { 0.0f, 0.0f };

    SmoothedValue delayTimeMs;
    SmoothedValue feedbackAmount;
    SmoothedValue toneCoefficient;
    SmoothedValue wetMix;
    SmoothedValue stereoSpreadAmount;
};
} // namespace ufx

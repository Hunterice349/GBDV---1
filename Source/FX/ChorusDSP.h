#pragma once

#include <vector>

namespace ufx
{
class ChorusDSP final
{
public:
    struct Parameters
    {
        float rateHz = 0.8f;
        float depth = 0.5f;
        float mix = 0.35f;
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

    double currentSampleRate = 44100.0;
    int channelLimit = 2;
    int rampLength = 882;
    int writePosition = 0;
    double lfoPhase = 0.0;
    double lfoIncrement = 0.0;

    std::vector<float> delayBuffers[2];
    SmoothedValue rate;
    SmoothedValue depth;
    SmoothedValue wetMix;
};
} // namespace ufx

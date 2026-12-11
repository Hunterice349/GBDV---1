#pragma once

namespace ufx
{
class CompressorDSP final
{
public:
    struct Parameters
    {
        float thresholdDb = -18.0f;
        float ratio = 3.0f;
        float attackMs = 10.0f;
        float releaseMs = 100.0f;
        float kneeDb = 6.0f;
        float makeupDb = 0.0f;
        float mix = 1.0f;
        bool enabled = true;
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
        void setTarget(float value, int samples) noexcept;
        float next() noexcept;
    };

    static float finiteOr(float value, float fallback) noexcept;
    static float dbToGain(float db) noexcept;
    static float compressionGainDb(float inputDb, float thresholdDb,
                                   float ratio, float kneeDb) noexcept;

    double sampleRate = 44100.0;
    int channelLimit = 2;
    int smoothingSamples = 882;
    float envelope = 0.0f;
    SmoothedValue threshold;
    SmoothedValue ratio;
    SmoothedValue attackCoefficient;
    SmoothedValue releaseCoefficient;
    SmoothedValue knee;
    SmoothedValue makeupGain;
    SmoothedValue wetMix;
};
} // namespace ufx

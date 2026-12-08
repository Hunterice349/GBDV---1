#pragma once
namespace ufx
{
class HardClipDSP final
{
public:
    struct Parameters
    {
        float inputGainDb = 0.0f;
        float threshold = 0.75f;
        float levelDb = 0.0f;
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
        float current = 0.0f, target = 0.0f, step = 0.0f;
        int samplesRemaining = 0;
        void reset(float value) noexcept;
        void setTarget(float value, int rampSamples) noexcept;
        float next() noexcept;
    };
    static float decibelsToGain(float decibels) noexcept;
    int channelLimit = 2;
    int rampLength = 882;
    SmoothedValue inputGain, clipThreshold, outputGain, wetMix;
};
} // namespace ufx

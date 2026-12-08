#pragma once

namespace ufx
{
class FuzzDSP final
{
public:
    struct Parameters
    {
        float driveDb = 24.0f;
        float tone = 0.55f;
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
        float current = 0.0f;
        float target = 0.0f;
        float step = 0.0f;
        int samplesRemaining = 0;

        void reset(float value) noexcept;
        void setTarget(float value, int rampSamples) noexcept;
        float next() noexcept;
    };

    static float decibelsToGain(float decibels) noexcept;

    double currentSampleRate = 44100.0;
    int channelLimit = 2;
    int rampLength = 882;
    float dcBlockCoefficient = 0.0f;

    SmoothedValue driveGain;
    SmoothedValue toneCoefficient;
    SmoothedValue outputGain;
    SmoothedValue wetMix;

    float previousInput[2] {};
    float toneState[2] {};
    float previousToneInput[2] {};
    float previousHighPassOutput[2] {};
};
} // namespace ufx

#pragma once

namespace ufx
{
class CabinetDSP final
{
public:
    struct Parameters
    {
        float driveDb = 8.0f;
        float lowCutHz = 75.0f;
        float highCutHz = 7500.0f;
        float presence = 0.45f;
        float micBlend = 0.35f;
        float micPosition = 0.5f;
        float levelDb = 0.0f;
        float mix = 1.0f;
        bool enabled = false;
        float micAGainDb = 0.0f;
        float micBGainDb = 0.0f;
        float micAPosition = 0.35f;
        float micBPosition = 0.65f;
        bool micAEnabled = true;
        bool micBEnabled = true;
    };

    void prepare(double sampleRate, int maximumChannels) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& parameters) noexcept;
    void processBlock(float* const* channels, int numChannels, int numSamples) noexcept;

private:
    struct SmoothedValue
    {
        float current = 0.0f, target = 0.0f, step = 0.0f;
        int remaining = 0;
        void reset(float value) noexcept;
        void setTarget(float value, int samples) noexcept;
        float next() noexcept;
    };

    static float decibelsToGain(float db) noexcept;
    double sampleRateHz = 44100.0;
    int channelLimit = 2;
    int rampSamples = 882;
    SmoothedValue driveGain, lowCut, highCut, presence, micBlend, micPosition, outputGain, wetMix;
    SmoothedValue micAGain, micBGain, micAPan, micBPan, micAOn, micBOn;
    float previousA[2] {}, previousB[2] {};
    float highPassA[2] {}, highPassB[2] {};
    float lowPassA[2] {}, lowPassB[2] {};
};
} // namespace ufx

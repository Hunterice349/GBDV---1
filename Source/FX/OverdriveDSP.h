#pragma once

#include <cstddef>

namespace ufx
{
class OverdriveDSP final
{
public:
    struct Parameters
    {
        float driveDb = 12.0f;
        float tone = 0.65f;
        float levelDb = 0.0f;
        float mix = 1.0f;
        bool enabled = true;
        float bassDb = 0.0f, midDb = 0.0f, trebleDb = 0.0f;
        float boostDb = 0.0f, midFrequencyHz = 900.0f, gate = 0.0f;
        bool boostEnabled = false;
        bool boostPre = false;
        float bodyDb = 0.0f;
        float presenceDb = 0.0f;
    };

    void prepare(double sampleRate, int maximumChannels) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& parameters) noexcept;

    // Processes one mono or stereo block. The pointer array and channel buffers
    // are owned by the caller; this function never allocates memory.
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

    static float finiteOrZero(float value) noexcept;
    static float decibelsToGain(float decibels) noexcept;

    double currentSampleRate = 44100.0;
    int channelLimit = 2;
    int rampLength = 882;
    float dcBlockCoefficient = 0.0f;

    SmoothedValue driveGain;
    SmoothedValue toneCoefficient;
    SmoothedValue outputGain;
    SmoothedValue wetMix;
    SmoothedValue bassGain, midGain, trebleGain, boostGain;
    SmoothedValue bodyGain, presenceGain;
    SmoothedValue midBandCoefficient, midBandLowCoefficient, gateAmount;
    float lowBandCoefficient = 0.0f, postHighPassCoefficient = 0.0f;
    float bodyLowCoefficient = 0.0f, bodyHighCoefficient = 0.0f;
    float presenceLowCoefficient = 0.0f, presenceHighCoefficient = 0.0f;
    float gateAttackCoefficient = 0.0f, gateReleaseCoefficient = 0.0f;
    float preMidLowState[2] {}, preMidHighState[2] {};
    float lowBandState[2] {}, postHighState[2] {}, gateEnvelope[2] {};
    float bodyLowState[2] {}, bodyHighState[2] {};
    float presenceLowState[2] {}, presenceHighState[2] {};
    float gateGain[2] { 1.0f, 1.0f };

    bool boostEnabledState = false;
    bool boostPreState = false;
    float previousInput[2] {};
    float previousToneInput[2] {};
    float previousHighPassOutput[2] {};
    float toneState[2] {};
};
} // namespace ufx

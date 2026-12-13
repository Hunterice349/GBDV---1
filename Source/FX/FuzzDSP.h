#pragma once

namespace ufx
{
class FuzzDSP final
{
public:
    enum class TransistorModel { germanium = 0, silicon = 1 };
    enum class CircuitModel { fuzzFace = 0, bigMuff = 1 };

    struct Parameters
    {
        float driveDb = 24.0f;
        float tone = 0.55f; // Legacy state compatibility; the pedal has no Tone control.
        float levelDb = 0.0f;
        float mix = 1.0f;
        bool enabled = true;
        TransistorModel transistorModel = TransistorModel::germanium;
        CircuitModel circuitModel = CircuitModel::fuzzFace;
    };

    void prepare(double sampleRate, int maximumChannels) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters&) noexcept;
    void processBlock(float* const* channels, int numChannels, int numSamples) noexcept;

private:
    struct SmoothedValue
    {
        float current = 0.0f, target = 0.0f, step = 0.0f;
        int samplesRemaining = 0;
        void reset(float) noexcept;
        void setTarget(float, int) noexcept;
        float next() noexcept;
    };

    struct ModelState
    {
        float oversampleInput = 0.0f;
        float previousInput = 0.0f, inputHighPass = 0.0f, inputLowPass = 0.0f;
        float previousStageOne = 0.0f, interstageHighPass = 0.0f;
        float feedback = 0.0f, envelope = 0.0f;
        float previousOutput = 0.0f, outputHighPass = 0.0f;
    };

    struct BigMuffState
    {
        float oversampleInput = 0.0f;
        float previousInput = 0.0f, inputHighPass = 0.0f;
        float toneLowPass = 0.0f;
    };

    struct ModelSpec
    {
        float q1Gain = 1.0f, q2Gain = 1.0f;
        float q1Bias = 0.0f, q2Bias = 0.0f;
        float positiveKnee = 1.0f, negativeKnee = 1.0f;
        float feedback = 0.2f, leakage = 0.0f, supplySag = 0.0f;
        float inputLowPassHz = 8000.0f;
    };

    static float decibelsToGain(float) noexcept;
    static float finiteOrZero(float) noexcept;
    static float highPass(float, float, float, float) noexcept;
    static float transistorStage(float, float, float, float, float) noexcept;
    float processModel(float, ModelState&, const ModelSpec&, float, float) noexcept;
    float processBigMuff(float, BigMuffState&, float, float) noexcept;

    double currentSampleRate = 44100.0;
    int channelLimit = 2, rampLength = 882;
    float inputHighPassCoefficient = 0.0f, interstageHighPassCoefficient = 0.0f;
    float outputHighPassCoefficient = 0.0f, germaniumInputLowPass = 0.0f, siliconInputLowPass = 0.0f;
    float bigMuffToneCoefficient = 0.0f;
    float envelopeAttack = 0.0f, envelopeReleaseGermanium = 0.0f, envelopeReleaseSilicon = 0.0f;
    SmoothedValue fuzzAmount, outputGain, wetMix, siliconBlend, bigMuffBlend, bigMuffTone;
    ModelState germaniumState[2] {}, siliconState[2] {};
    BigMuffState bigMuffState[2] {};
};
} // namespace ufx

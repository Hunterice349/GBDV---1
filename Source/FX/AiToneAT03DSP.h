#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace ufx
{
class AiToneAT03DSP final
{
public:
    enum class Mode { vibra, phaser, tremolo, flanger, chorus, rotary, liquid, autoWah, stutter, ring, lowBit };
    enum class Routing { serial, parallel };
    struct Parameters
    {
        float speed = 0.8f;
        float depth = 0.5f;
        float control = 0.5f;
        Mode mode = Mode::chorus;
        Routing routing = Routing::serial;
        bool enabled = true;
    };
    void prepare(double sampleRate, int maximumChannels);
    void reset() noexcept;
    void setParameters(const Parameters&) noexcept;
    void processBlock(float* const* channels, int numChannels, int numSamples) noexcept;

private:
    static float finiteClamp(float value, float low, float high, float fallback) noexcept;
    float readDelay(int channel, double samples) const noexcept;
    void writeDelay(int channel, float value) noexcept;
    double sampleRateHz = 44100.0;
    int channelLimit = 2, writeIndex = 0, rampSamples = 882;
    std::uint64_t sampleCounter = 0;
    std::array<std::vector<float>, 2> delay;
    std::array<std::array<float, 6>, 2> allpass {};
    std::array<float, 2> lowpass {}, envelope {}, previousWet {}, heldSample {};
    double phase = 0.0, rotaryPhase = 0.0;
    float speed = 0.8f, depth = 0.5f, control = 0.5f;
    float targetSpeed = 0.8f, targetDepth = 0.5f, targetControl = 0.5f;
    float speedStep = 0.0f, depthStep = 0.0f, controlStep = 0.0f;
    int remaining = 0;
    Parameters current {};
    // 20 ms transition ramp prevents hard clicks when bypass, routing or mode changes.
    float effectBlend = 1.0f, effectBlendTarget = 1.0f, effectBlendStep = 0.0f;
    int effectBlendRemaining = 0;
    bool restartBlendAfterFade = false;
};
} // namespace ufx

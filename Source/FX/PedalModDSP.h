#pragma once

#include <array>
#include <vector>

namespace ufx
{
class PedalModDSP final
{
public:
    enum class Mode { phaser, ringModulator, flanger, tremolo, vibrato, delay };

    struct Parameters
    {
        float rateHz = 0.8f;
        float depth = 0.5f;
        float mix = 0.35f;
        float feedback = 0.15f;
        float tone = 0.7f;
        float width = 0.9f;
        bool enabled = false;
    };

    explicit PedalModDSP(Mode mode = Mode::phaser) noexcept : effectMode(mode) {}
    void prepare(double sampleRate, int maximumChannels);
    void reset() noexcept;
    void setParameters(const Parameters& parameters) noexcept;
    void processBlock(float* const* channels, int numChannels, int numSamples) noexcept;

private:
    struct Smoothed
    {
        float current = 0.0f, target = 0.0f, step = 0.0f;
        int remaining = 0;
        void reset(float value) noexcept;
        void set(float value, int samples) noexcept;
        float next() noexcept;
    };

    static float safe(float value, float low, float high, float fallback) noexcept;
    float readDelay(int channel, double delaySamples) const noexcept;
    void writeDelay(int channel, float value) noexcept;

    Mode effectMode;
    double sampleRateHz = 44100.0;
    int channelLimit = 2;
    int rampSamples = 882;
    int writeIndex = 0;
    double phase = 0.0;
    std::array<std::vector<float>, 2> delay;
    std::array<float, 2> lowPassState {};
    std::array<std::array<float, 4>, 2> allpassState {};
    std::array<float, 2> phaserFeedbackState {};

    Smoothed rate, depth, wet, feedback, tone, width;
};
} // namespace ufx

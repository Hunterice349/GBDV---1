#include "FX/ParametricEQDSP.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

float rms(const std::vector<float>& data, std::size_t start)
{
    double sum = 0.0;
    for (std::size_t i = start; i < data.size(); ++i)
        sum += static_cast<double>(data[i]) * data[i];
    return static_cast<float>(std::sqrt(sum / static_cast<double>(data.size() - start)));
}

void testThreeBandToneShaping()
{
    constexpr int count = 48000;
    constexpr double sr = 48000.0;
    ufx::ParametricEQDSP eq;
    eq.prepare(sr, 2);
    eq.setParameters({ 9.0f, 0.0f, 1000.0f, 0.9f, -8.0f, 0.0f, 1.0f, true });

    std::vector<float> left(count), right(count);
    for (int i = 0; i < count; ++i)
    {
        const float t = static_cast<float>(i / sr);
        left[static_cast<std::size_t>(i)] = 0.2f * std::sin(6.28318530718f * 90.0f * t);
        right[static_cast<std::size_t>(i)] = 0.2f * std::sin(6.28318530718f * 90.0f * t);
    }
    const auto dry = left;
    float* channels[] { left.data(), right.data() };
    eq.processBlock(channels, 2, count);
    require(rms(left, 4000) > rms(dry, 4000) * 1.8f,
            "Low shelf boost must measurably increase low-frequency energy");
    for (std::size_t i = 0; i < left.size(); ++i)
    {
        require(std::isfinite(left[i]) && std::isfinite(right[i]),
                "Stereo EQ output must remain finite");
        require(std::abs(left[i] - right[i]) < 1.0e-6f,
                "Identical stereo input must remain channel matched");
    }
}

void testBypassAndMonoSafety()
{
    constexpr int count = 12000;
    ufx::ParametricEQDSP eq;
    eq.prepare(44100.0, 1);
    eq.setParameters({ 12.0f, -12.0f, 250.0f, 3.5f, 12.0f, 0.0f, 1.0f, false });
    std::vector<float> mono(count);
    for (int i = 0; i < count; ++i)
        mono[static_cast<std::size_t>(i)] = 0.25f * std::sin(0.03f * static_cast<float>(i));
    const auto original = mono;
    float* channels[] { mono.data() };
    eq.processBlock(channels, 1, count);
    for (std::size_t i = 10000; i < mono.size(); ++i)
        require(std::abs(mono[i] - original[i]) < 1.0e-5f,
                "Disabled EQ must settle to transparent bypass");
}

void testInvalidValuesAndExtraChannels()
{
    constexpr int count = 2048;
    ufx::ParametricEQDSP eq;
    eq.prepare(std::numeric_limits<double>::quiet_NaN(), 2);
    eq.setParameters({
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(), -100.0f, 0.0f,
        std::numeric_limits<float>::quiet_NaN(), 99.0f, 4.0f, true
    });
    std::array<std::vector<float>, 3> audio {
        std::vector<float>(count, 0.2f), std::vector<float>(count, -0.1f),
        std::vector<float>(count, 0.3f)
    };
    float* channels[] { audio[0].data(), audio[1].data(), audio[2].data() };
    eq.processBlock(channels, 3, count);
    for (const auto& channel : audio)
        for (const auto sample : channel)
            require(std::isfinite(sample) && std::abs(sample) <= 16.0f,
                    "Invalid parameters and extra channels must not create invalid output");
    for (const auto sample : audio[2])
        require(sample == 0.0f, "Unsupported channels must be cleared safely");
}
}

int main()
{
    testThreeBandToneShaping();
    testBypassAndMonoSafety();
    testInvalidValuesAndExtraChannels();
    std::cout << "All Parametric EQ DSP tests passed.\n";
    return EXIT_SUCCESS;
}

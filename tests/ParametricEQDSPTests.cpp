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

void testBlockPartitionAndAutomationSafety()
{
    constexpr int count = 24000;
    constexpr double sampleRate = 96000.0;
    ufx::ParametricEQDSP wholeBlock;
    ufx::ParametricEQDSP splitBlocks;
    wholeBlock.prepare(sampleRate, 2);
    splitBlocks.prepare(sampleRate, 2);

    const ufx::ParametricEQDSP::Parameters parameters {
        -12.0f, 15.0f, 7200.0f, 3.8f, 11.0f, -3.0f, 0.85f, true
    };
    wholeBlock.setParameters(parameters);
    splitBlocks.setParameters(parameters);

    std::array<std::vector<float>, 2> whole {
        std::vector<float>(count), std::vector<float>(count)
    };
    std::array<std::vector<float>, 2> split = whole;
    for (int i = 0; i < count; ++i)
    {
        const float sample = 0.35f * std::sin(0.017f * static_cast<float>(i))
            + 0.08f * std::sin(0.31f * static_cast<float>(i));
        whole[0][static_cast<std::size_t>(i)] = sample;
        whole[1][static_cast<std::size_t>(i)] = sample * 0.7f;
    }
    split = whole;

    float* wholeChannels[] { whole[0].data(), whole[1].data() };
    wholeBlock.processBlock(wholeChannels, 2, count);

    int offset = 0;
    constexpr std::array<int, 7> blockSizes { 1, 17, 127, 64, 511, 9, 257 };
    std::size_t blockIndex = 0;
    while (offset < count)
    {
        const int block = std::min(blockSizes[blockIndex % blockSizes.size()], count - offset);
        float* splitChannels[] {
            split[0].data() + offset, split[1].data() + offset
        };
        splitBlocks.processBlock(splitChannels, 2, block);
        offset += block;
        ++blockIndex;
    }

    for (std::size_t channel = 0; channel < whole.size(); ++channel)
        for (std::size_t i = 0; i < whole[channel].size(); ++i)
        {
            require(std::isfinite(whole[channel][i]) && std::isfinite(split[channel][i]),
                    "High sample-rate EQ automation must remain finite");
            require(std::abs(whole[channel][i] - split[channel][i]) < 1.0e-6f,
                    "EQ output must not depend on host audio block partitioning");
        }
}
void testAggressiveAutomationSettlesWithoutSelfOscillation()
{
    for (const double sampleRate : { 44100.0, 96000.0, 192000.0 })
    {
        ufx::ParametricEQDSP eq;
        eq.prepare(sampleRate, 2);

        constexpr int blockSize = 32;
        std::array<std::vector<float>, 2> audio {
            std::vector<float>(blockSize, 0.0f),
            std::vector<float>(blockSize, 0.0f)
        };
        audio[0][0] = 0.8f;
        audio[1][0] = -0.55f;

        float peak = 0.0f;
        const int automationBlocks = static_cast<int>(sampleRate * 2.0 / blockSize);
        for (int block = 0; block < automationBlocks; ++block)
        {
            const bool alternate = (block & 1) != 0;
            eq.setParameters({
                alternate ? 18.0f : -18.0f,
                alternate ? -18.0f : 18.0f,
                alternate ? 16000.0f : 40.0f,
                4.0f,
                alternate ? -18.0f : 18.0f,
                0.0f,
                1.0f,
                true
            });

            float* channels[] { audio[0].data(), audio[1].data() };
            eq.processBlock(channels, 2, blockSize);
            std::fill(audio[0].begin(), audio[0].end(), 0.0f);
            std::fill(audio[1].begin(), audio[1].end(), 0.0f);
            for (const auto& channel : audio)
                for (const float sample : channel)
                {
                    require(std::isfinite(sample),
                            "Aggressive EQ automation must never produce NaN or infinity");
                    peak = std::max(peak, std::abs(sample));
                }
        }

        eq.setParameters({ 0.0f, 0.0f, 1000.0f, 0.9f, 0.0f, 0.0f, 0.0f, false });
        const int settlingBlocks = static_cast<int>(sampleRate * 3.0 / blockSize);
        float tailPeak = 0.0f;
        for (int block = 0; block < settlingBlocks; ++block)
        {
            float* channels[] { audio[0].data(), audio[1].data() };
            eq.processBlock(channels, 2, blockSize);
            for (const auto& channel : audio)
                for (const float sample : channel)
                {
                    require(std::isfinite(sample),
                            "EQ tail must remain finite after extreme automation");
                    tailPeak = std::max(tailPeak, std::abs(sample));
                }
        }

        require(peak <= 16.0f, "EQ automation output must respect its safety ceiling");
        require(tailPeak < 1.0e-3f,
                "EQ must settle to silence after aggressive parameter automation");
    }
}

}

int main()
{
    testThreeBandToneShaping();
    testBypassAndMonoSafety();
    testInvalidValuesAndExtraChannels();
    testBlockPartitionAndAutomationSafety();
    testAggressiveAutomationSettlesWithoutSelfOscillation();
    std::cout << "All Parametric EQ DSP tests passed.\n";
    return EXIT_SUCCESS;
}

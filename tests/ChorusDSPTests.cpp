#include "FX/ChorusDSP.h"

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

void testZeroMixIsTransparent()
{
    ufx::ChorusDSP dsp;
    dsp.prepare(48000.0, 1);
    dsp.setParameters({ 1.2f, 0.9f, 0.0f, true });

    std::vector<float> audio(4096, 0.25f);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

    for (const auto sample : audio)
        require(std::abs(sample - 0.25f) < 1.0e-6f, "Zero MIX must be fully dry");
}

void testDisabledChorusIsTransparent()
{
    ufx::ChorusDSP dsp;
    dsp.prepare(44100.0, 1);
    dsp.setParameters({ 2.0f, 1.0f, 0.8f, false });

    std::vector<float> audio(4096, 0.3f);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

    for (std::size_t i = 1200; i < audio.size(); ++i)
        require(std::abs(audio[i] - 0.3f) < 1.0e-6f, "Disabled Chorus must pass dry signal");
}

void testChorusModulatesSignalAndKeepsStereoIndependent()
{
    ufx::ChorusDSP dsp;
    dsp.prepare(48000.0, 2);
    dsp.setParameters({ 0.8f, 1.0f, 1.0f, true });

    std::vector<float> left(12000);
    std::vector<float> right(12000);
    for (std::size_t i = 0; i < left.size(); ++i)
    {
        const auto phase = 6.283185307179586 * 440.0 * static_cast<double>(i) / 48000.0;
        left[i] = static_cast<float>(0.35 * std::sin(phase));
        right[i] = static_cast<float>(0.25 * std::sin(phase));
    }

    const auto originalLeft = left;
    const auto originalRight = right;
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));

    bool changed = false;
    for (std::size_t i = 1500; i < left.size(); ++i)
    {
        require(std::isfinite(left[i]) && std::isfinite(right[i]),
                "Stereo Chorus output must remain finite");
        changed = changed || std::abs(left[i] - originalLeft[i]) > 1.0e-3f;
    }
    require(changed, "Enabled Chorus must change the signal");
    require(std::abs(left[8000] - right[8000]) > 1.0e-5f,
            "Stereo channels must retain independent input and modulation");
}

void testInvalidValuesCannotPropagate()
{
    ufx::ChorusDSP dsp;
    dsp.prepare(192000.0, 1);
    dsp.setParameters({
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -10.0f,
        true
    });

    std::vector<float> audio {
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(),
        1.0e30f,
        -1.0e30f
    };
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

    for (const auto sample : audio)
        require(std::isfinite(sample), "Invalid input and parameters must not propagate NaN/Inf");
}

void testSilenceRemainsSilent()
{
    ufx::ChorusDSP dsp;
    dsp.prepare(96000.0, 2);
    dsp.setParameters({ 4.0f, 1.0f, 1.0f, true });

    std::vector<float> left(2048, 0.0f);
    std::vector<float> right(2048, 0.0f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));

    for (const auto sample : left)
        require(std::abs(sample) < 1.0e-7f, "Left-channel silence must remain silent");
    for (const auto sample : right)
        require(std::abs(sample) < 1.0e-7f, "Right-channel silence must remain silent");
}
}

int main()
{
    testZeroMixIsTransparent();
    testDisabledChorusIsTransparent();
    testChorusModulatesSignalAndKeepsStereoIndependent();
    testInvalidValuesCannotPropagate();
    testSilenceRemainsSilent();

    std::cout << "All Chorus DSP tests passed.\n";
    return EXIT_SUCCESS;
}

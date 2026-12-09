#include "FX/PedalModDSP.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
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

void exercise(ufx::PedalModDSP::Mode mode, const char* name)
{
    constexpr int sampleCount = 12000;
    constexpr double sampleRate = 48000.0;
    ufx::PedalModDSP effect(mode);
    effect.prepare(sampleRate, 2);
    effect.setParameters({ 2.2f, 0.8f, 0.85f, 0.25f, 0.8f, 0.9f, true });

    std::array<std::vector<float>, 2> data {
        std::vector<float>(sampleCount), std::vector<float>(sampleCount)
    };
    for (int i = 0; i < sampleCount; ++i)
    {
        const float input = 0.35f * std::sin(6.28318530718f * 220.0f
            * static_cast<float>(i) / static_cast<float>(sampleRate));
        data[0][static_cast<std::size_t>(i)] = input;
        data[1][static_cast<std::size_t>(i)] = input * 0.8f;
    }
    const auto original = data;
    float* channels[] { data[0].data(), data[1].data() };
    effect.processBlock(channels, 2, sampleCount);

    float difference = 0.0f;
    for (std::size_t ch = 0; ch < data.size(); ++ch)
        for (std::size_t i = 0; i < data[ch].size(); ++i)
        {
            require(std::isfinite(data[ch][i]), name);
            require(std::abs(data[ch][i]) <= 12.0f, "DSP output must remain bounded");
            difference = std::max(difference, std::abs(data[ch][i] - original[ch][i]));
        }
    require(difference > 1.0e-4f, name);

    effect.reset();
    effect.setParameters({ 0.8f, 0.0f, 0.0f, 0.0f, 0.7f, 0.5f, false });
    effect.processBlock(channels, 2, sampleCount);
    for (const auto& channel : data)
        for (const auto sample : channel)
            require(std::isfinite(sample), "Reset/bypass path must remain finite");
}
}

int main()
{
    exercise(ufx::PedalModDSP::Mode::phaser, "Phaser must process audio");
    exercise(ufx::PedalModDSP::Mode::ringModulator, "Ring Modulator must process audio");
    exercise(ufx::PedalModDSP::Mode::flanger, "Flanger must process audio");
    exercise(ufx::PedalModDSP::Mode::tremolo, "Tremolo must process audio");
    exercise(ufx::PedalModDSP::Mode::vibrato, "Vibrato must process audio");
    exercise(ufx::PedalModDSP::Mode::delay, "Delay must process audio");
    std::cout << "All pedal modulation/time DSP tests passed.\n";
    return EXIT_SUCCESS;
}

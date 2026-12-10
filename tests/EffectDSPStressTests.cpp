#include "FX/OverdriveDSP.h"
#include "FX/FuzzDSP.h"
#include "FX/HardClipDSP.h"
#include "FX/ChorusDSP.h"
#include "FX/PedalModDSP.h"
#include "FX/CabinetDSP.h"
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

template <typename Prepare, typename SetParameters, typename Process>
void exerciseAtRate(const char* name, double sampleRate, float outputLimit,
                    Prepare prepare, SetParameters setParameters, Process process)
{
    const int sampleCount = std::max(4096, static_cast<int>(std::ceil(sampleRate * 0.03)) + 64);
    constexpr std::array<int, 4> blockPattern { 1, 17, 64, 257 };

    prepare(sampleRate, 2);

    std::array<std::vector<float>, 3> audio {
        std::vector<float>(sampleCount),
        std::vector<float>(sampleCount),
        std::vector<float>(sampleCount, 0.75f)
    };
    for (int i = 0; i < sampleCount; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(sampleRate);
        const float signal = 0.55f * std::sin(6.28318530718f * 173.0f * t)
                           + 0.20f * std::sin(6.28318530718f * 2311.0f * t);
        audio[0][static_cast<std::size_t>(i)] = signal;
        audio[1][static_cast<std::size_t>(i)] = -0.8f * signal;
    }

    float* channels[] { audio[0].data(), audio[1].data(), audio[2].data() };
    int position = 0;
    int blockIndex = 0;
    while (position < sampleCount)
    {
        const int requested = blockPattern[static_cast<std::size_t>(blockIndex % blockPattern.size())];
        const int blockSize = std::min(requested, sampleCount - position);
        const int automationStep = blockIndex % 2;
        setParameters(automationStep, true);
        float* blockChannels[] {
            channels[0] + position, channels[1] + position, channels[2] + position
        };
        process(blockChannels, 3, blockSize);
        position += blockSize;
        ++blockIndex;
    }

    for (const auto& channel : audio)
        for (const float sample : channel)
            require(std::isfinite(sample), name);
    for (std::size_t ch = 0; ch < 2; ++ch)
        for (const float sample : audio[ch])
            require(std::abs(sample) <= outputLimit, "DSP output must stay within its documented safety ceiling");
    for (const float sample : audio[2])
        require(sample == 0.0f, "Unsupported extra channels must be cleared");

    // Every effect must return to an unprocessed dry signal after its bypass
    // ramp, including when automation has just moved its parameters.
    std::fill(audio[0].begin(), audio[0].end(), 0.125f);
    std::fill(audio[1].begin(), audio[1].end(), -0.125f);
    std::fill(audio[2].begin(), audio[2].end(), 0.5f);
    setParameters(0, false);
    const int settleSamples = static_cast<int>(std::ceil(sampleRate * 0.025));
    int remaining = settleSamples + 64;
    int offset = 0;
    while (remaining > 0)
    {
        const int count = std::min(remaining, 113);
        float* blockChannels[] {
            channels[0] + offset, channels[1] + offset, channels[2] + offset
        };
        process(blockChannels, 3, count);
        offset += count;
        remaining -= count;
    }

    for (int i = settleSamples; i < settleSamples + 64; ++i)
    {
        require(std::abs(audio[0][static_cast<std::size_t>(i)] - 0.125f) < 1.0e-5f,
                "Bypassed left channel must be dry after the smoothing ramp");
        require(std::abs(audio[1][static_cast<std::size_t>(i)] + 0.125f) < 1.0e-5f,
                "Bypassed right channel must be dry after the smoothing ramp");
    }
    for (int i = 0; i < settleSamples + 64; ++i)
        require(audio[2][static_cast<std::size_t>(i)] == 0.0f,
                "Unsupported extra channel must remain silent during bypass");
}

void testAllEffectsAcrossSampleRates()
{
    constexpr std::array<double, 4> rates { 8000.0, 44100.0, 96000.0, 192000.0 };

    for (const double sampleRate : rates)
    {
        ufx::OverdriveDSP overdrive;
        exerciseAtRate("Overdrive must remain finite under automation", sampleRate, 16.0f,
            [&](double rate, int channels) { overdrive.prepare(rate, channels); },
            [&](int step, bool enabled)
            {
                overdrive.setParameters({ step == 0 ? 36.0f : 0.0f,
                    step == 0 ? 1.0f : 0.0f, step == 0 ? 12.0f : -24.0f, 1.0f, enabled });
            },
            [&](float* const* channels, int count, int samples) { overdrive.processBlock(channels, count, samples); });

        ufx::FuzzDSP fuzz;
        exerciseAtRate("Fuzz must remain finite under automation", sampleRate, 16.0f,
            [&](double rate, int channels) { fuzz.prepare(rate, channels); },
            [&](int step, bool enabled)
            {
                fuzz.setParameters({ step == 0 ? 48.0f : 0.0f,
                    step == 0 ? 1.0f : 0.0f, step == 0 ? 12.0f : -24.0f, 1.0f, enabled });
            },
            [&](float* const* channels, int count, int samples) { fuzz.processBlock(channels, count, samples); });

        ufx::HardClipDSP clip;
        exerciseAtRate("Hard Clip must remain finite under automation", sampleRate, 16.0f,
            [&](double rate, int channels) { clip.prepare(rate, channels); },
            [&](int step, bool enabled)
            {
                clip.setParameters({ step == 0 ? 36.0f : 0.0f,
                    step == 0 ? 0.05f : 1.0f, step == 0 ? 12.0f : -24.0f, 1.0f, enabled });
            },
            [&](float* const* channels, int count, int samples) { clip.processBlock(channels, count, samples); });

        ufx::ChorusDSP chorus;
        exerciseAtRate("Chorus must remain finite under automation", sampleRate, 16.0f,
            [&](double rate, int channels) { chorus.prepare(rate, channels); },
            [&](int step, bool enabled)
            {
                chorus.setParameters({ step == 0 ? 5.0f : 0.05f,
                    step == 0 ? 1.0f : 0.0f, 1.0f, step == 0 ? 0.45f : 0.0f,
                    step == 0 ? 1.0f : 0.0f, step == 0 ? 1.0f : 0.0f, enabled });
            },
            [&](float* const* channels, int count, int samples) { chorus.processBlock(channels, count, samples); });

        ufx::CabinetDSP cabinet;
        exerciseAtRate("Amp/Cabinet must remain finite under automation", sampleRate, 12.0f,
            [&](double rate, int channels) { cabinet.prepare(rate, channels); },
            [&](int step, bool enabled)
            {
                cabinet.setParameters({ step == 0 ? 30.0f : 0.0f,
                    step == 0 ? 250.0f : 20.0f, step == 0 ? 18000.0f : 1500.0f,
                    step == 0 ? 1.0f : 0.0f, step == 0 ? 1.0f : 0.0f,
                    step == 0 ? 1.0f : 0.0f, step == 0 ? 12.0f : -24.0f, 1.0f, enabled });
            },
            [&](float* const* channels, int count, int samples) { cabinet.processBlock(channels, count, samples); });

        ufx::ParametricEQDSP eq;
        exerciseAtRate("Parametric EQ must remain finite under automation", sampleRate, 16.0f,
            [&](double rate, int channels) { eq.prepare(rate, channels); },
            [&](int step, bool enabled)
            {
                eq.setParameters({ step == 0 ? 18.0f : -18.0f,
                    step == 0 ? 18.0f : -18.0f, step == 0 ? 16000.0f : 40.0f,
                    step == 0 ? 4.0f : 0.25f, step == 0 ? -18.0f : 18.0f,
                    step == 0 ? 12.0f : -18.0f, 1.0f, enabled });
            },
            [&](float* const* channels, int count, int samples) { eq.processBlock(channels, count, samples); });

        for (const auto mode : { ufx::PedalModDSP::Mode::phaser,
                                 ufx::PedalModDSP::Mode::ringModulator,
                                 ufx::PedalModDSP::Mode::flanger,
                                 ufx::PedalModDSP::Mode::tremolo,
                                 ufx::PedalModDSP::Mode::vibrato,
                                 ufx::PedalModDSP::Mode::delay })
        {
            ufx::PedalModDSP modulation(mode);
            exerciseAtRate("Pedal modulation/time effects must remain finite under automation",
                sampleRate, 12.0f,
                [&](double rate, int channels) { modulation.prepare(rate, channels); },
                [&](int step, bool enabled)
                {
                    const float rate = mode == ufx::PedalModDSP::Mode::ringModulator
                        ? (step == 0 ? 2000.0f : 30.0f)
                        : (mode == ufx::PedalModDSP::Mode::delay
                            ? (step == 0 ? 1500.0f : 80.0f)
                            : (step == 0 ? 20.0f : 0.05f));
                    modulation.setParameters({ rate, step == 0 ? 1.0f : 0.0f,
                        1.0f, step == 0 ? 0.75f : 0.0f,
                        step == 0 ? 1.0f : 0.0f, step == 0 ? 1.0f : 0.0f, enabled });
                },
                [&](float* const* channels, int count, int samples)
                {
                    modulation.processBlock(channels, count, samples);
                });
        }
    }
}


template <typename Prepare, typename Configure, typename Process>
void exerciseNonFiniteAndExtremeInputs(const char* name, float outputLimit,
                                       Prepare prepare, Configure configure, Process process)
{
    constexpr int sampleCount = 32;
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float infinity = std::numeric_limits<float>::infinity();
    const float largest = std::numeric_limits<float>::max();
    const std::array<float, 10> inputs {
        0.0f, nan, infinity, -infinity, largest, -largest,
        1.0e30f, -1.0e30f, 0.25f, -0.25f
    };

    prepare(44100.0, 2);
    configure();

    std::array<std::vector<float>, 3> audio {
        std::vector<float>(sampleCount),
        std::vector<float>(sampleCount),
        std::vector<float>(sampleCount, 0.75f)
    };
    for (int i = 0; i < sampleCount; ++i)
    {
        audio[0][static_cast<std::size_t>(i)] =
            inputs[static_cast<std::size_t>(i) % inputs.size()];
        audio[1][static_cast<std::size_t>(i)] =
            inputs[(static_cast<std::size_t>(i) * 3u + 1u) % inputs.size()];
    }

    float* channels[] { audio[0].data(), audio[1].data(), audio[2].data() };
    process(channels, 3, sampleCount);

    for (std::size_t channel = 0; channel < 2; ++channel)
        for (const float sample : audio[channel])
        {
            require(std::isfinite(sample), name);
            require(std::abs(sample) <= outputLimit,
                    "Adversarial input must not exceed the DSP safety ceiling");
        }

    for (const float sample : audio[2])
        require(sample == 0.0f, "Unsupported extra channels must be cleared for adversarial input");
}

void testNonFiniteAndExtremeInputs()
{
    ufx::OverdriveDSP overdrive;
    exerciseNonFiniteAndExtremeInputs("Overdrive must contain NaN/Inf and extreme finite input", 16.0f,
        [&](double rate, int channels) { overdrive.prepare(rate, channels); },
        [&] { overdrive.setParameters({ 24.0f, 0.65f, 0.0f, 1.0f, true }); },
        [&](float* const* channels, int count, int samples) { overdrive.processBlock(channels, count, samples); });

    ufx::FuzzDSP fuzz;
    exerciseNonFiniteAndExtremeInputs("Fuzz must contain NaN/Inf and extreme finite input", 16.0f,
        [&](double rate, int channels) { fuzz.prepare(rate, channels); },
        [&] { fuzz.setParameters({ 24.0f, 0.55f, 0.0f, 1.0f, true }); },
        [&](float* const* channels, int count, int samples) { fuzz.processBlock(channels, count, samples); });

    ufx::HardClipDSP clip;
    exerciseNonFiniteAndExtremeInputs("Hard Clip must contain NaN/Inf and extreme finite input", 16.0f,
        [&](double rate, int channels) { clip.prepare(rate, channels); },
        [&] { clip.setParameters({ 12.0f, 0.7f, 0.0f, 1.0f, true }); },
        [&](float* const* channels, int count, int samples) { clip.processBlock(channels, count, samples); });

    ufx::ChorusDSP chorus;
    exerciseNonFiniteAndExtremeInputs("Chorus must contain NaN/Inf and extreme finite input", 16.0f,
        [&](double rate, int channels) { chorus.prepare(rate, channels); },
        [&] { chorus.setParameters({ 0.8f, 0.5f, 1.0f, 0.2f, 0.7f, 0.9f, true }); },
        [&](float* const* channels, int count, int samples) { chorus.processBlock(channels, count, samples); });

    ufx::CabinetDSP cabinet;
    exerciseNonFiniteAndExtremeInputs("Cabinet must contain NaN/Inf and extreme finite input", 12.0f,
        [&](double rate, int channels) { cabinet.prepare(rate, channels); },
        [&] { cabinet.setParameters({ 8.0f, 75.0f, 7500.0f, 0.45f, 0.35f,
                                      0.5f, 0.0f, 1.0f, true }); },
        [&](float* const* channels, int count, int samples) { cabinet.processBlock(channels, count, samples); });

    ufx::ParametricEQDSP eq;
    exerciseNonFiniteAndExtremeInputs("Parametric EQ must contain NaN/Inf and extreme finite input", 16.0f,
        [&](double rate, int channels) { eq.prepare(rate, channels); },
        [&] { eq.setParameters({ 0.0f, 0.0f, 1000.0f, 0.9f, 0.0f, 0.0f, 1.0f, true }); },
        [&](float* const* channels, int count, int samples) { eq.processBlock(channels, count, samples); });

    constexpr std::array<ufx::PedalModDSP::Mode, 6> modes {
        ufx::PedalModDSP::Mode::phaser,
        ufx::PedalModDSP::Mode::ringModulator,
        ufx::PedalModDSP::Mode::flanger,
        ufx::PedalModDSP::Mode::tremolo,
        ufx::PedalModDSP::Mode::vibrato,
        ufx::PedalModDSP::Mode::delay
    };
    for (const auto mode : modes)
    {
        ufx::PedalModDSP modulation(mode);
        const float rate = mode == ufx::PedalModDSP::Mode::ringModulator ? 440.0f
            : (mode == ufx::PedalModDSP::Mode::delay ? 420.0f : 1.0f);
        exerciseNonFiniteAndExtremeInputs(
            "Pedal modulation/time effects must contain NaN/Inf and extreme finite input",
            12.0f,
            [&](double sampleRate, int channels) { modulation.prepare(sampleRate, channels); },
            [&] { modulation.setParameters({ rate, 0.8f, 1.0f, 0.5f, 0.7f, 0.9f, true }); },
            [&](float* const* channels, int count, int samples)
            {
                modulation.processBlock(channels, count, samples);
            });
    }
}

} // namespace

int main()
{
    testAllEffectsAcrossSampleRates();
    testNonFiniteAndExtremeInputs();
    std::cout << "All cross-effect DSP stress tests passed.\n";
    return EXIT_SUCCESS;
}

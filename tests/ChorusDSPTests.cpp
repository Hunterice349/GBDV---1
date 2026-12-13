#include "FX/ChorusDSP.h"

#include <algorithm>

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

std::vector<float> makeSine(int count, float amplitude = 0.3f)
{
    std::vector<float> result(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i)
    {
        const auto phase = 6.283185307179586 * 440.0 * static_cast<double>(i) / 48000.0;
        result[static_cast<std::size_t>(i)] = amplitude * static_cast<float>(std::sin(phase));
    }
    return result;
}

void testZeroMixIsTransparent()
{
    ufx::ChorusDSP dsp;
    dsp.prepare(48000.0, 1);
    dsp.setParameters({ 1.2f, 0.9f, 0.0f, 0.2f, 0.4f, 1.0f, true });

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
    dsp.setParameters({ 2.0f, 1.0f, 0.8f, 0.2f, 0.7f, 1.0f, false });

    std::vector<float> audio(4096, 0.3f);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

    for (std::size_t i = 1200; i < audio.size(); ++i)
        require(std::abs(audio[i] - 0.3f) < 1.0e-6f, "Disabled Chorus must pass dry signal");
}

void testStereoWidthControlsChannelMotion()
{
    auto leftNarrow = makeSine(12000);
    auto rightNarrow = leftNarrow;
    ufx::ChorusDSP narrow;
    narrow.prepare(48000.0, 2);
    narrow.setParameters({ 0.8f, 1.0f, 1.0f, 0.0f, 0.8f, 0.0f, true });
    float* narrowChannels[] { leftNarrow.data(), rightNarrow.data() };
    narrow.processBlock(narrowChannels, 2, static_cast<int>(leftNarrow.size()));

    for (std::size_t i = 1000; i < leftNarrow.size(); ++i)
        require(std::abs(leftNarrow[i] - rightNarrow[i]) < 1.0e-6f,
                "Zero stereo width must keep identical channels aligned");

    auto leftWide = makeSine(12000);
    auto rightWide = leftWide;
    ufx::ChorusDSP wide;
    wide.prepare(48000.0, 2);
    wide.setParameters({ 0.8f, 1.0f, 1.0f, 0.0f, 0.8f, 1.0f, true });
    float* wideChannels[] { leftWide.data(), rightWide.data() };
    wide.processBlock(wideChannels, 2, static_cast<int>(leftWide.size()));

    bool channelsDiffer = false;
    for (std::size_t i = 1000; i < leftWide.size(); ++i)
        channelsDiffer = channelsDiffer
            || std::abs(leftWide[i] - rightWide[i]) > 1.0e-4f;
    require(channelsDiffer, "Full stereo width must create independent L/R modulation");
}

void testAT03TremoloModeModulatesAmplitude()
{
    ufx::ChorusDSP dsp;
    dsp.prepare(48000.0, 1);
    // AT-03 Tremolo: SPEED 2 Hz, full DEPTH, CTRL at triangle-wave setting.
    dsp.setParameters({ 2.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, true, true });

    std::vector<float> audio(12000, 0.25f);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

    float minimum = 1.0f;
    float maximum = 0.0f;
    for (const auto sample : audio)
    {
        require(std::isfinite(sample), "AT-03 Tremolo must remain finite");
        minimum = std::min(minimum, sample);
        maximum = std::max(maximum, sample);
    }
    require(minimum < 0.02f, "Full-depth AT-03 Tremolo must reach a deep amplitude dip");
    require(maximum > 0.10f, "AT-03 Tremolo must preserve audible signal between dips");
}

void testFeedbackCreatesControlledTail()
{
    constexpr int sampleCount = 12000;
    std::vector<float> noFeedback(static_cast<std::size_t>(sampleCount), 0.0f);
    std::vector<float> withFeedback(static_cast<std::size_t>(sampleCount), 0.0f);
    noFeedback[0] = 1.0f;
    withFeedback[0] = 1.0f;

    ufx::ChorusDSP dryFeedback;
    dryFeedback.prepare(48000.0, 1);
    dryFeedback.setParameters({ 0.8f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, true });
    float* dryChannels[] { noFeedback.data() };
    dryFeedback.processBlock(dryChannels, 1, sampleCount);

    ufx::ChorusDSP echoFeedback;
    echoFeedback.prepare(48000.0, 1);
    echoFeedback.setParameters({ 0.8f, 0.0f, 1.0f, 0.4f, 1.0f, 0.0f, true });
    float* echoChannels[] { withFeedback.data() };
    echoFeedback.processBlock(echoChannels, 1, sampleCount);

    double dryTailEnergy = 0.0;
    double feedbackTailEnergy = 0.0;
    for (int i = 1800; i < sampleCount; ++i)
    {
        dryTailEnergy += static_cast<double>(noFeedback[static_cast<std::size_t>(i)])
            * noFeedback[static_cast<std::size_t>(i)];
        feedbackTailEnergy += static_cast<double>(withFeedback[static_cast<std::size_t>(i)])
            * withFeedback[static_cast<std::size_t>(i)];
    }
    require(feedbackTailEnergy > dryTailEnergy + 1.0e-8,
            "Feedback must extend the modulated delay tail");
}

void testInvalidValuesCannotPropagate()
{
    ufx::ChorusDSP dsp;
    dsp.prepare(192000.0, 1);
    dsp.setParameters({
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -10.0f,
        std::numeric_limits<float>::infinity(),
        std::numeric_limits<float>::quiet_NaN(),
        -2.0f,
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
    dsp.setParameters({ 4.0f, 1.0f, 1.0f, 0.4f, 0.4f, 1.0f, true });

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

void testExtremeSampleRateIsBounded()
{
    ufx::ChorusDSP dsp;
    dsp.prepare(1.0e300, 2);
    dsp.setParameters({ 1.0f, 0.7f, 0.5f, 0.2f, 0.7f, 0.8f, true });
    std::vector<float> left(512, 0.4f), right(512, -0.4f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));
    for (const auto sample : left)
        require(std::isfinite(sample), "Extreme sample rate must not destabilise Chorus");
    for (const auto sample : right)
        require(std::isfinite(sample), "Extreme sample rate must not destabilise stereo Chorus");
}


void testAllTenAT03ModesProcessSafely()
{
    const std::array<ufx::ChorusDSP::Mode, 10> modes {
        ufx::ChorusDSP::Mode::chorus, ufx::ChorusDSP::Mode::tremolo,
        ufx::ChorusDSP::Mode::flanger, ufx::ChorusDSP::Mode::phaser,
        ufx::ChorusDSP::Mode::vibrato, ufx::ChorusDSP::Mode::phase,
        ufx::ChorusDSP::Mode::liquid, ufx::ChorusDSP::Mode::autoWah,
        ufx::ChorusDSP::Mode::slowRing, ufx::ChorusDSP::Mode::loBit
    };

    for (const auto mode : modes)
    {
        ufx::ChorusDSP dsp;
        dsp.prepare(48000.0, 2);
        dsp.setParameters({ 2.1f, 0.85f, 1.0f, 0.22f, 0.68f, 0.8f,
                            true, false, mode });
        std::vector<float> left(12000), right(12000);
        for (std::size_t i = 0; i < left.size(); ++i)
        {
            const float sample = 0.32f * std::sin(6.28318530718f * 220.0f
                * static_cast<float>(i) / 48000.0f);
            left[i] = sample;
            right[i] = sample * 0.83f;
        }
        const auto originalLeft = left;
        float* channels[] { left.data(), right.data() };
        dsp.processBlock(channels, 2, static_cast<int>(left.size()));

        float difference = 0.0f;
        for (std::size_t i = 0; i < left.size(); ++i)
        {
            require(std::isfinite(left[i]) && std::isfinite(right[i]),
                    "Every AT-03 mode must produce finite stereo output");
            require(std::abs(left[i]) <= 16.0f && std::abs(right[i]) <= 16.0f,
                    "Every AT-03 mode must keep output bounded");
            difference = std::max(difference, std::abs(left[i] - originalLeft[i]));
        }
        require(difference > 1.0e-5f, "Every selectable AT-03 mode must process audio");
    }
}

void testAT03ModeSwitchingAndMonoSafety()
{
    ufx::ChorusDSP dsp;
    dsp.prepare(44100.0, 1);
    std::vector<float> audio(8192, 0.2f);
    float* channels[] { audio.data() };
    for (int mode = 0; mode < 10; ++mode)
    {
        dsp.setParameters({ 1.7f, 0.7f, 0.8f, 0.15f, 0.6f, 0.5f,
            true, false, static_cast<ufx::ChorusDSP::Mode>(mode) });
        dsp.processBlock(channels, 1, static_cast<int>(audio.size()));
        for (const auto sample : audio)
            require(std::isfinite(sample), "Live AT-03 mode switching must remain finite");
    }
}

int main()
{
    testExtremeSampleRateIsBounded();
    testAllTenAT03ModesProcessSafely();
    testAT03ModeSwitchingAndMonoSafety();

    testZeroMixIsTransparent();
    testDisabledChorusIsTransparent();
    testStereoWidthControlsChannelMotion();
    testAT03TremoloModeModulatesAmplitude();
    testFeedbackCreatesControlledTail();
    testInvalidValuesCannotPropagate();
    testSilenceRemainsSilent();

    std::cout << "All Chorus DSP tests passed.\n";
    return EXIT_SUCCESS;
}

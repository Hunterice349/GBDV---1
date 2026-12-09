#include "FX/DelayDSP.h"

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

void warmUpSmoothing(ufx::DelayDSP& dsp)
{
    std::vector<float> silence(1200, 0.0f);
    float* channels[] { silence.data() };
    dsp.processBlock(channels, 1, static_cast<int>(silence.size()));
}

void testDisabledAndZeroMixAreTransparent()
{
    for (const bool enabled : { false, true })
    {
        ufx::DelayDSP dsp;
        dsp.prepare(48000.0, 1);
        dsp.setParameters({ 120.0f, 0.4f, 0.7f, enabled ? 0.0f : 0.8f, 0.5f, enabled });

        std::vector<float> audio(8192, 0.25f);
        float* channels[] { audio.data() };
        dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

        for (const auto sample : audio)
            require(std::abs(sample - 0.25f) < 1.0e-6f,
                    "Disabled or zero-MIX delay must remain fully dry");
    }
}

void testImpulseAppearsAtExpectedDelay()
{
    constexpr int delaySamples = 480;
    std::vector<float> audio(2400, 0.0f);
    audio[0] = 0.5f;

    ufx::DelayDSP dsp;
    dsp.prepare(48000.0, 1);
    dsp.setParameters({ 10.0f, 0.0f, 1.0f, 1.0f, 0.0f, true });
    warmUpSmoothing(dsp);

    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

    require(std::abs(audio[delaySamples] - 0.5f) < 0.02f,
            "An impulse must appear at the configured delay time");
    require(std::abs(audio[0]) < 1.0e-6f,
            "Full wet mix must remove the immediate dry impulse");
}

void testFeedbackCreatesDecayingRepeats()
{
    constexpr int sampleCount = 5000;
    std::vector<float> audio(static_cast<std::size_t>(sampleCount), 0.0f);
    audio[0] = 1.0f;

    ufx::DelayDSP dsp;
    dsp.prepare(48000.0, 1);
    dsp.setParameters({ 10.0f, 0.5f, 1.0f, 1.0f, 0.0f, true });
    warmUpSmoothing(dsp);

    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, sampleCount);

    require(std::abs(audio[480]) > 0.4f,
            "First delayed repeat must be present");
    require(std::abs(audio[960]) > 0.15f && std::abs(audio[960]) < std::abs(audio[480]),
            "Feedback repeat must decay instead of growing");
}

void testStereoSpreadSeparatesDelayTimes()
{
    std::vector<float> left(6000, 0.0f);
    std::vector<float> right(6000, 0.0f);
    left[0] = 1.0f;
    right[0] = 1.0f;

    ufx::DelayDSP dsp;
    dsp.prepare(48000.0, 2);
    dsp.setParameters({ 20.0f, 0.0f, 1.0f, 1.0f, 1.0f, true });
    std::vector<float> silenceLeft(1200, 0.0f);
    std::vector<float> silenceRight(1200, 0.0f);
    float* warmupChannels[] { silenceLeft.data(), silenceRight.data() };
    dsp.processBlock(warmupChannels, 2, static_cast<int>(silenceLeft.size()));

    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));

    bool differs = false;
    for (std::size_t i = 1; i < left.size(); ++i)
        differs = differs || std::abs(left[i] - right[i]) > 1.0e-4f;
    require(differs, "Stereo spread must create different left/right delay times");
}

void testInvalidInputsAndParametersStayFinite()
{
    ufx::DelayDSP dsp;
    dsp.prepare(192000.0, 2);
    dsp.setParameters({
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(),
        std::numeric_limits<float>::quiet_NaN(),
        100.0f,
        true
    });

    std::vector<float> left(4096, 1.0e30f);
    std::vector<float> right(4096, std::numeric_limits<float>::quiet_NaN());
    left[0] = std::numeric_limits<float>::infinity();
    right[0] = -std::numeric_limits<float>::infinity();

    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));

    for (const auto sample : left)
        require(std::isfinite(sample), "Left channel must never output NaN or infinity");
    for (const auto sample : right)
        require(std::isfinite(sample), "Right channel must never output NaN or infinity");
}

void testMonoAndStereoBuffersAreSafe()
{
    ufx::DelayDSP mono;
    mono.prepare(44100.0, 1);
    mono.setParameters({ 25.0f, 0.3f, 0.8f, 0.4f, 0.2f, true });
    std::vector<float> monoAudio(2048, 0.1f);
    float* monoChannels[] { monoAudio.data() };
    mono.processBlock(monoChannels, 1, static_cast<int>(monoAudio.size()));

    ufx::DelayDSP stereo;
    stereo.prepare(96000.0, 2);
    stereo.setParameters({ 25.0f, 0.3f, 0.8f, 0.4f, 0.2f, true });
    std::vector<float> left(2048, 0.1f);
    std::vector<float> right(2048, -0.1f);
    float* stereoChannels[] { left.data(), right.data() };
    stereo.processBlock(stereoChannels, 2, static_cast<int>(left.size()));

    for (const auto sample : monoAudio)
        require(std::isfinite(sample), "Mono processing must remain finite");
    for (const auto sample : left)
        require(std::isfinite(sample), "Stereo left processing must remain finite");
    for (const auto sample : right)
        require(std::isfinite(sample), "Stereo right processing must remain finite");
}
}

int main()
{
    testDisabledAndZeroMixAreTransparent();
    testImpulseAppearsAtExpectedDelay();
    testFeedbackCreatesDecayingRepeats();
    testStereoSpreadSeparatesDelayTimes();
    testInvalidInputsAndParametersStayFinite();
    testMonoAndStereoBuffersAreSafe();

    std::cout << "All Delay DSP tests passed.\n";
    return EXIT_SUCCESS;
}

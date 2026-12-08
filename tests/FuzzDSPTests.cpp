#include "FX/FuzzDSP.h"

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

void testMixAtZeroIsTransparent()
{
    ufx::FuzzDSP dsp;
    dsp.prepare(48000.0, 1);
    dsp.setParameters({ 42.0f, 0.2f, 8.0f, 0.0f, true });

    std::vector<float> audio(2048, 0.25f);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

    for (std::size_t i = 1900; i < audio.size(); ++i)
        require(std::abs(audio[i] - 0.25f) < 1.0e-6f, "Fuzz MIX at zero must be dry");
}

void testDisabledFuzzPassesDrySignal()
{
    ufx::FuzzDSP dsp;
    dsp.prepare(44100.0, 1);
    dsp.setParameters({ 48.0f, 0.0f, 0.0f, 1.0f, false });

    std::vector<float> audio(2048, 0.35f);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

    for (std::size_t i = 1900; i < audio.size(); ++i)
        require(std::abs(audio[i] - 0.35f) < 1.0e-6f, "Disabled Fuzz must pass dry signal");
}

void testFuzzChangesSignalAndRemainsFinite()
{
    ufx::FuzzDSP dsp;
    dsp.prepare(96000.0, 2);
    dsp.setParameters({ 42.0f, 0.8f, -3.0f, 1.0f, true });

    std::vector<float> left(2048, 0.8f);
    std::vector<float> right(2048, -0.8f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));

    bool changed = false;
    for (std::size_t i = 0; i < left.size(); ++i)
    {
        require(std::isfinite(left[i]) && std::isfinite(right[i]), "Stereo Fuzz output must be finite");
        if (i > 1200)
            changed = changed || std::abs(left[i] - 0.8f) > 1.0e-3f;
    }
    require(changed, "Enabled Fuzz must process the signal");
}

void testInvalidValuesCannotPropagateNan()
{
    ufx::FuzzDSP dsp;
    dsp.prepare(192000.0, 1);
    dsp.setParameters({
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -1000.0f,
        4.0f,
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
        require(std::isfinite(sample), "Invalid input and parameters must not produce NaN/Inf");
}

void testStereoChannelsRemainIndependent()
{
    ufx::FuzzDSP dsp;
    dsp.prepare(48000.0, 2);
    dsp.setParameters({ 30.0f, 0.5f, 0.0f, 1.0f, true });

    std::vector<float> left(512, 0.5f);
    std::vector<float> right(512, 0.0f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));

    for (const auto sample : right)
        require(std::abs(sample) < 1.0e-7f, "Fuzz must not leak left channel into right channel");
}

void testSilenceRemainsSilent()
{
    ufx::FuzzDSP dsp;
    dsp.prepare(44100.0, 2);
    dsp.setParameters({ 36.0f, 0.5f, 6.0f, 1.0f, true });

    std::vector<float> left(256, 0.0f);
    std::vector<float> right(256, 0.0f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));

    for (const auto sample : left)
        require(std::abs(sample) < 1.0e-7f, "Left-channel silence must remain silent");
    for (const auto sample : right)
        require(std::abs(sample) < 1.0e-7f, "Right-channel silence must remain silent");
}
} // namespace

void testExtremeSampleRateIsBounded()
{
    ufx::FuzzDSP dsp;
    dsp.prepare(1.0e300, 2);
    dsp.setParameters({ 30.0f, 0.6f, 0.0f, 1.0f, true });
    std::vector<float> left(512, 0.4f), right(512, -0.4f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));
    for (const auto sample : left)
        require(std::isfinite(sample), "Extreme sample rate must not destabilise Fuzz");
    for (const auto sample : right)
        require(std::isfinite(sample), "Extreme sample rate must not destabilise stereo Fuzz");
}

int main()
{
    testExtremeSampleRateIsBounded();

    testMixAtZeroIsTransparent();
    testDisabledFuzzPassesDrySignal();
    testFuzzChangesSignalAndRemainsFinite();
    testInvalidValuesCannotPropagateNan();
    testStereoChannelsRemainIndependent();
    testSilenceRemainsSilent();

    std::cout << "All Fuzz DSP tests passed.\n";
    return EXIT_SUCCESS;
}

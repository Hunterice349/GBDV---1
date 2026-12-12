#include "FX/OverdriveDSP.h"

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

void testDryWetZeroIsTransparent()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(48000.0, 1);
    dsp.setParameters({ 30.0f, 0.2f, 8.0f, 0.0f, true });

    std::vector<float> audio(2048, 0.25f);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

    for (std::size_t i = 1900; i < audio.size(); ++i)
        require(std::abs(audio[i] - 0.25f) < 1.0e-6f, "MIX at zero must be dry");
}

void testEnabledSwitchBypassesWetSignal()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(44100.0, 1);
    dsp.setParameters({ 36.0f, 0.0f, 0.0f, 1.0f, false });

    std::vector<float> audio(2048, 0.35f);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));

    for (std::size_t i = 1900; i < audio.size(); ++i)
        require(std::abs(audio[i] - 0.35f) < 1.0e-6f, "Disabled effect must pass dry signal");
}

void testDriveChangesSignalAndRemainsFinite()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(96000.0, 2);
    dsp.setParameters({ 30.0f, 0.8f, -3.0f, 1.0f, true });

    std::vector<float> left(2048, 0.8f);
    std::vector<float> right(2048, -0.8f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));

    bool changed = false;
    for (std::size_t i = 0; i < left.size(); ++i)
    {
        require(std::isfinite(left[i]) && std::isfinite(right[i]), "Stereo output must be finite");
        if (i > 1200)
            changed = changed || std::abs(left[i] - 0.8f) > 1.0e-3f;
    }
    require(changed, "Enabled Overdrive must process the signal");
}

void testInvalidInputCannotPropagateNan()
{
    ufx::OverdriveDSP dsp;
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

void testEmpressDriveControlsRemainFinite()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(48000.0, 2);
    ufx::OverdriveDSP::Parameters parameters;
    parameters.driveDb = 24.0f; parameters.tone = 0.65f; parameters.levelDb = -2.0f;
    parameters.mix = 1.0f; parameters.enabled = true;
    parameters.bassDb = 5.0f; parameters.midDb = -3.0f; parameters.trebleDb = 4.0f;
    parameters.boostDb = 9.0f; parameters.midFrequencyHz = 1250.0f;
    parameters.gate = 45.0f; parameters.boostEnabled = true;
    dsp.setParameters(parameters);
    std::vector<float> left(4096), right(4096);
    for (std::size_t i = 0; i < left.size(); ++i)
    {
        const float sample = 0.35f * std::sin(2.0f * 3.14159265f * 440.0f
            * static_cast<float>(i) / 48000.0f);
        left[i] = sample; right[i] = -sample;
    }
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));
    for (std::size_t i = 0; i < left.size(); ++i)
        require(std::isfinite(left[i]) && std::isfinite(right[i]),
            "Drive EQ, boost and gate must remain finite");
}

void testSilentInputRemainsSilent()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(44100.0, 2);
    dsp.setParameters({ 24.0f, 0.5f, 6.0f, 1.0f, true });

    std::vector<float> left(256, 0.0f);
    std::vector<float> right(256, 0.0f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));

    for (const auto sample : left)
        require(std::abs(sample) < 1.0e-7f, "Silence must remain silent");
    for (const auto sample : right)
        require(std::abs(sample) < 1.0e-7f, "Stereo silence must remain silent");
}
} // namespace

void testExtremeSampleRateIsBounded()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(1.0e300, 2);
    dsp.setParameters({ 24.0f, 0.6f, 0.0f, 1.0f, true });
    std::vector<float> left(512, 0.4f), right(512, -0.4f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));
    for (const auto sample : left)
        require(std::isfinite(sample), "Extreme sample rate must not destabilise Overdrive");
    for (const auto sample : right)
        require(std::isfinite(sample), "Extreme sample rate must not destabilise stereo Overdrive");
}

int main()
{
    testExtremeSampleRateIsBounded();

    testDryWetZeroIsTransparent();
    testEnabledSwitchBypassesWetSignal();
    testDriveChangesSignalAndRemainsFinite();
    testInvalidInputCannotPropagateNan();
    testEmpressDriveControlsRemainFinite();
    testSilentInputRemainsSilent();

    std::cout << "All Overdrive DSP tests passed.\n";
    return EXIT_SUCCESS;
}

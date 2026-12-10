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

bool allFinite(const std::vector<float>& samples)
{
    for (const auto sample : samples)
        if (!std::isfinite(sample))
            return false;

    return true;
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

    require(allFinite(audio), "Invalid input and parameters must not produce NaN/Inf");
    for (const auto sample : audio)
        require(std::abs(sample) <= 16.0f, "Output must remain inside the safety ceiling");
}

void testInvalidParameterMatrixRemainsFinite()
{
    const auto nan = std::numeric_limits<float>::quiet_NaN();
    const auto inf = std::numeric_limits<float>::infinity();
    const ufx::OverdriveDSP::Parameters cases[] {
        { nan, nan, nan, nan, true },
        { inf, -inf, inf, inf, true },
        { -inf, inf, -inf, -inf, false },
        { 1.0e30f, -1.0e30f, 1.0e30f, 1.0e30f, true },
        { -1.0e30f, 1.0e30f, -1.0e30f, -1.0e30f, true }
    };

    for (const auto& parameters : cases)
    {
        ufx::OverdriveDSP dsp;
        dsp.prepare(48000.0, 2);
        dsp.setParameters(parameters);

        std::vector<float> left(512, 0.75f);
        std::vector<float> right(512, -0.75f);
        float* channels[] { left.data(), right.data() };
        dsp.processBlock(channels, 2, static_cast<int>(left.size()));

        require(allFinite(left) && allFinite(right),
                "Extreme and non-finite parameter combinations must remain finite");
    }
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

void testNullChannelAndEmptyBlockAreSafe()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(48000.0, 2);
    dsp.setParameters({ 24.0f, 0.5f, 0.0f, 1.0f, true });

    std::vector<float> right(128, 0.2f);
    float* channels[] { nullptr, right.data() };

    dsp.processBlock(nullptr, 2, 128);
    dsp.processBlock(channels, 2, 0);
    dsp.processBlock(channels, 0, 128);
    dsp.processBlock(channels, 2, 128);

    require(allFinite(right), "A null channel pointer and empty blocks must be safe");
}

void testUnsupportedExtraChannelsAreCleared()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(48000.0, 2);

    std::vector<float> left(64, 0.1f);
    std::vector<float> right(64, -0.1f);
    std::vector<float> extra(64, 0.9f);
    float* channels[] { left.data(), right.data(), extra.data() };

    dsp.processBlock(channels, 3, 64);

    require(allFinite(left) && allFinite(right) && allFinite(extra),
            "All supplied channel buffers must remain finite");
    for (const auto sample : extra)
        require(sample == 0.0f, "Unsupported extra channels must be cleared");
}

void testInvalidSampleRateFallsBackSafely()
{
    const double invalidRates[] {
        0.0,
        -44100.0,
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity()
    };

    for (const auto sampleRate : invalidRates)
    {
        ufx::OverdriveDSP dsp;
        dsp.prepare(sampleRate, 2);
        dsp.setParameters({ 36.0f, 1.0f, 12.0f, 1.0f, true });

        std::vector<float> left(1024, 0.5f);
        std::vector<float> right(1024, -0.5f);
        float* channels[] { left.data(), right.data() };
        dsp.processBlock(channels, 2, static_cast<int>(left.size()));

        require(allFinite(left) && allFinite(right),
                "Invalid sample rates must fall back without producing non-finite audio");
    }
}

void testResetClearsInternalHistory()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(48000.0, 1);
    dsp.setParameters({ 30.0f, 0.9f, 0.0f, 1.0f, true });

    std::vector<float> signal(512, 0.8f);
    float* signalChannels[] { signal.data() };
    dsp.processBlock(signalChannels, 1, static_cast<int>(signal.size()));
    dsp.reset();

    std::vector<float> silence(128, 0.0f);
    float* silenceChannels[] { silence.data() };
    dsp.processBlock(silenceChannels, 1, static_cast<int>(silence.size()));

    require(allFinite(silence), "Reset output must remain finite");
    for (const auto sample : silence)
        require(std::abs(sample) < 1.0e-7f, "Reset must clear filter history");
}
} // namespace

int main()
{
    testDryWetZeroIsTransparent();
    testEnabledSwitchBypassesWetSignal();
    testDriveChangesSignalAndRemainsFinite();
    testInvalidInputCannotPropagateNan();
    testInvalidParameterMatrixRemainsFinite();
    testSilentInputRemainsSilent();
    testNullChannelAndEmptyBlockAreSafe();
    testUnsupportedExtraChannelsAreCleared();
    testInvalidSampleRateFallsBackSafely();
    testResetClearsInternalHistory();

    std::cout << "All Overdrive DSP resilience tests passed.\n";
    return EXIT_SUCCESS;
}

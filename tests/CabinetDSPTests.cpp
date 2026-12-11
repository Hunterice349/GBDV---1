#include "FX/CabinetDSP.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
void require(bool ok, const char* message)
{
    if (!ok) { std::cerr << "FAILED: " << message << '\n'; std::exit(EXIT_FAILURE); }
}

void testDistinctMicVoicings()
{
    constexpr int n = 12000;
    std::vector<float> a(n), b(n);
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float>(i) / 48000.0f;
        a[static_cast<std::size_t>(i)] = b[static_cast<std::size_t>(i)] =
            0.3f * std::sin(6.2831853f * 180.0f * t) + 0.15f * std::sin(6.2831853f * 5200.0f * t);
    }
    ufx::CabinetDSP left, right;
    left.prepare(48000.0, 1); right.prepare(48000.0, 1);
    left.setParameters({8.0f, 75.0f, 6500.0f, 0.35f, 0.0f, 0.2f, 0.0f, 1.0f, true});
    right.setParameters({8.0f, 75.0f, 9500.0f, 0.85f, 1.0f, 0.8f, 0.0f, 1.0f, true});
    float* ca[] { a.data() }; float* cb[] { b.data() };
    left.processBlock(ca, 1, n); right.processBlock(cb, 1, n);
    float difference = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        require(std::isfinite(a[static_cast<std::size_t>(i)]), "Mic A output finite");
        require(std::isfinite(b[static_cast<std::size_t>(i)]), "Mic B output finite");
        difference = std::max(difference, std::abs(a[static_cast<std::size_t>(i)] - b[static_cast<std::size_t>(i)]));
    }
    require(difference > 0.01f, "Two microphone voicings must sound different");
}

void testMonoStereoAndInvalidValues()
{
    ufx::CabinetDSP dsp;
    dsp.prepare(96000.0, 2);
    dsp.setParameters({std::numeric_limits<float>::quiet_NaN(), 20.0f, 18000.0f,
        0.7f, 0.4f, 0.5f, 0.0f, 1.0f, true});
    std::vector<float> l(2048, 0.25f), r(2048, -0.2f);
    float* channels[] { l.data(), r.data() };
    dsp.processBlock(channels, 2, 2048);
    for (float v : l) require(std::isfinite(v), "Left cabinet output finite");
    for (float v : r) require(std::isfinite(v), "Right cabinet output finite");
}

void testIndependentMicLevelsAndPositions()
{
    constexpr int n = 8192;
    std::vector<float> left(n), right(n);
    for (int i = 0; i < n; ++i)
    {
        const float sample = 0.2f * std::sin(6.2831853f * 220.0f
            * static_cast<float>(i) / 48000.0f);
        left[static_cast<std::size_t>(i)] = sample;
        right[static_cast<std::size_t>(i)] = sample;
    }
    ufx::CabinetDSP dsp;
    dsp.prepare(48000.0, 2);
    ufx::CabinetDSP::Parameters p;
    p.enabled = true;
    p.micBlend = 0.5f;
    p.micAPosition = 0.0f;
    p.micBPosition = 1.0f;
    p.micAGainDb = 6.0f;
    p.micBGainDb = -6.0f;
    dsp.setParameters(p);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, n);
    float leftEnergy = 0.0f, rightEnergy = 0.0f;
    for (int i = 7000; i < n; ++i)
    {
        leftEnergy += std::abs(left[static_cast<std::size_t>(i)]);
        rightEnergy += std::abs(right[static_cast<std::size_t>(i)]);
    }
    require(leftEnergy > 0.0f && rightEnergy > 0.0f,
        "Both independent microphone paths must contribute to stereo output");
    require(std::isfinite(leftEnergy) && std::isfinite(rightEnergy),
        "Independent microphone gain and pan remain finite");
}

void testSingleMicSwitchesAndBothOff()
{
    constexpr int n = 4096;
    std::vector<float> audio(n, 0.2f);
    ufx::CabinetDSP dsp;
    dsp.prepare(44100.0, 1);
    ufx::CabinetDSP::Parameters p;
    p.enabled = true;
    p.micAEnabled = false;
    p.micBEnabled = true;
    dsp.setParameters(p);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, n);
    for (float sample : audio) require(std::isfinite(sample), "Mic B solo remains finite");

    std::fill(audio.begin(), audio.end(), 0.2f);
    p.micAEnabled = false;
    p.micBEnabled = false;
    dsp.setParameters(p);
    dsp.processBlock(channels, 1, n);
    require(std::abs(audio.back() - 0.2f) < 1.0e-4f,
        "Disabling both mics safely returns the dry signal");
}

void testDryMixAndBypass()
{
    ufx::CabinetDSP dsp;
    dsp.prepare(44100.0, 1);
    dsp.setParameters({30.0f, 40.0f, 5000.0f, 1.0f, 1.0f, 1.0f, 6.0f, 0.0f, true});
    std::vector<float> audio(4096, 0.2f);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));
    require(std::abs(audio.back() - 0.2f) < 1.0e-5f, "Zero mix preserves dry input");
}
void testStereoMicPositionControlsPan()
{
    constexpr int n = 8192;
    std::vector<float> left(n), right(n);
    for (int i = 0; i < n; ++i)
    {
        const float sample = 0.2f * std::sin(6.2831853f * 220.0f
            * static_cast<float>(i) / 48000.0f);
        left[static_cast<std::size_t>(i)] = sample;
        right[static_cast<std::size_t>(i)] = sample;
    }
    ufx::CabinetDSP dsp;
    dsp.prepare(48000.0, 2);
    dsp.setParameters({8.0f, 75.0f, 7500.0f, 0.45f, 0.35f, 0.0f, 0.0f, 1.0f, true});
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, n);
    float leftEnergy = 0.0f, rightEnergy = 0.0f;
    for (int i = 7000; i < n; ++i)
    {
        leftEnergy += std::abs(left[static_cast<std::size_t>(i)]);
        rightEnergy += std::abs(right[static_cast<std::size_t>(i)]);
    }
    require(leftEnergy > rightEnergy + 1.0f,
        "Mic position at zero must place the cabinet return on the left channel");
}


}

int main()
{
    testDistinctMicVoicings();
    testMonoStereoAndInvalidValues();
    testDryMixAndBypass();
    testStereoMicPositionControlsPan();
    testIndependentMicLevelsAndPositions();
    testSingleMicSwitchesAndBothOff();
    std::cout << "All Cabinet DSP tests passed.\n";
    return EXIT_SUCCESS;
}

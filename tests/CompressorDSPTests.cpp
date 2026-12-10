#include "FX/CompressorDSP.h"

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
        std::cerr << "FAILED: " << message << '\\n';
        std::exit(EXIT_FAILURE);
    }
}

void process(ufx::CompressorDSP& dsp, std::vector<float>& left,
             std::vector<float>* right = nullptr)
{
    float* channels[] { left.data(), right != nullptr ? right->data() : nullptr };
    dsp.processBlock(channels, right != nullptr ? 2 : 1, static_cast<int>(left.size()));
}

void testMixZeroIsTransparent()
{
    ufx::CompressorDSP dsp;
    dsp.prepare(48000.0, 1);
    dsp.setParameters({ -40.0f, 12.0f, 0.1f, 5.0f, 0.0f, 18.0f, 0.0f, true });
    std::vector<float> audio(4096, 0.75f);
    process(dsp, audio);
    for (std::size_t i = 2048; i < audio.size(); ++i)
        require(std::abs(audio[i] - 0.75f) < 1.0e-6f, "MIX at zero must remain dry");
}

void testRatioOneIsTransparentWithoutMakeup()
{
    ufx::CompressorDSP dsp;
    dsp.prepare(44100.0, 1);
    dsp.setParameters({ -36.0f, 1.0f, 0.1f, 5.0f, 0.0f, 0.0f, 1.0f, true });
    std::vector<float> audio(4096, 0.5f);
    process(dsp, audio);
    for (std::size_t i = 2048; i < audio.size(); ++i)
        require(std::abs(audio[i] - 0.5f) < 1.0e-4f, "Ratio 1:1 must not compress");
}

void testSignalAboveThresholdIsReduced()
{
    ufx::CompressorDSP dsp;
    dsp.prepare(48000.0, 1);
    dsp.setParameters({ -24.0f, 8.0f, 0.1f, 80.0f, 0.0f, 0.0f, 1.0f, true });
    std::vector<float> audio(12000, 0.9f);
    process(dsp, audio);
    require(audio.back() < 0.5f, "Strong signal above threshold must be attenuated");
    require(audio.back() > 0.0f, "Compressor must not invert the signal");
}

void testStereoDetectorIsLinked()
{
    ufx::CompressorDSP dsp;
    dsp.prepare(48000.0, 2);
    dsp.setParameters({ -30.0f, 10.0f, 0.1f, 100.0f, 0.0f, 0.0f, 1.0f, true });
    std::vector<float> left(12000, 0.95f);
    std::vector<float> right(12000, 0.10f);
    process(dsp, left, &right);
    require(right.back() < 0.09f, "Loud left channel must trigger gain reduction on right");
    require(std::isfinite(left.back()) && std::isfinite(right.back()),
            "Linked stereo output must remain finite");
}

void testInvalidParametersAndSamplesStayFinite()
{
    ufx::CompressorDSP dsp;
    dsp.prepare(192000.0, 1);
    dsp.setParameters({
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -1.0f, 0.0f,
        std::numeric_limits<float>::quiet_NaN(),
        1000.0f, 2.0f, true
    });
    std::vector<float> audio {
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(),
        1.0e30f, -1.0e30f, 0.4f
    };
    process(dsp, audio);
    for (const float sample : audio)
        require(std::isfinite(sample), "Invalid input must never propagate NaN or infinity");
}

void testInvalidSampleRateIsBounded()
{
    ufx::CompressorDSP dsp;
    dsp.prepare(1.0e300, 2);
    dsp.setParameters({});
    std::vector<float> left(2048, 0.7f);
    std::vector<float> right(2048, -0.7f);
    process(dsp, left, &right);
    for (const float sample : left)
        require(std::isfinite(sample), "Extreme sample rate must remain safe");
    for (const float sample : right)
        require(std::isfinite(sample), "Extreme stereo sample rate must remain safe");
}
} // namespace

int main()
{
    testMixZeroIsTransparent();
    testRatioOneIsTransparentWithoutMakeup();
    testSignalAboveThresholdIsReduced();
    testStereoDetectorIsLinked();
    testInvalidParametersAndSamplesStayFinite();
    testInvalidSampleRateIsBounded();
    std::cout << "All Compressor DSP tests passed.\\n";
    return EXIT_SUCCESS;
}

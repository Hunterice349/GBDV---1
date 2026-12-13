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

void testFuzzRespondsAtQuietGuitarInputLevels()
{
    constexpr int n = 8192;
    constexpr float amplitude = 0.015f;
    std::vector<float> dry(static_cast<std::size_t>(n));
    std::vector<float> wet(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
    {
        const float sample = amplitude * std::sin(6.28318530717958647692f
            * 110.0f * static_cast<float>(i) / 48000.0f);
        dry[static_cast<std::size_t>(i)] = sample;
        wet[static_cast<std::size_t>(i)] = sample;
    }

    ufx::FuzzDSP dsp;
    dsp.prepare(48000.0, 1);
    dsp.setParameters({ 42.0f, 0.55f, 0.0f, 1.0f, true,
                        ufx::FuzzDSP::TransistorModel::germanium });
    float* channels[] { wet.data() };
    dsp.processBlock(channels, 1, n);

    double differenceEnergy = 0.0;
    for (int i = 1024; i < n; ++i)
    {
        const float output = wet[static_cast<std::size_t>(i)];
        require(std::isfinite(output), "Quiet-input Fuzz output must remain finite");
        const double difference = static_cast<double>(output - dry[static_cast<std::size_t>(i)]);
        differenceEnergy += difference * difference;
    }
    const double rmsDifference = std::sqrt(differenceEnergy / static_cast<double>(n - 1024));
    require(rmsDifference > 0.005,
            "Enabled Fuzz must audibly change a quiet guitar-level input, not only hot test signals");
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

void testFuzzAndVolumeControlsChangeTheSignal()
{
    constexpr int n=8192;std::vector<float> a(n),b(n);
    for(int i=0;i<n;++i){const float v=.28f*std::sin(6.28318530717958647692f*440.0f*i/48000.0f);a[i]=b[i]=v;}
    ufx::FuzzDSP low,high;low.prepare(48000,1);high.prepare(48000,1);
    low.setParameters({6,.55f,0,1,true});high.setParameters({42,.55f,0,1,true});
    float* ap[]={a.data()};float* bp[]={b.data()};low.processBlock(ap,1,n);high.processBlock(bp,1,n);
    double diff=0;for(int i=1024;i<n;++i)diff+=std::abs(static_cast<double>(a[i]-b[i]));
    require(diff>1.0,"FUZZ control must change transistor-stage saturation");
    std::vector<float> q(n),l(n);
    for(int i=0;i<n;++i){const float v=.25f*std::sin(6.28318530717958647692f*330.0f*i/48000.0f);q[i]=l[i]=v;}
    ufx::FuzzDSP quiet,loud;quiet.prepare(48000,1);loud.prepare(48000,1);
    quiet.setParameters({30,.55f,-12,1,true});loud.setParameters({30,.55f,6,1,true});
    float* qp[]={q.data()};float* lp[]={l.data()};quiet.processBlock(qp,1,n);loud.processBlock(lp,1,n);
    require(std::abs(l.back())>std::abs(q.back())*2.0f,"VOLUME control must change output level");
}
void testGermaniumAndSiliconHaveDistinctVoices()
{
    constexpr int n = 8192;
    std::vector<float> germaniumAudio(n), siliconAudio(n);
    for (int i = 0; i < n; ++i)
    {
        const float sample = 0.32f * std::sin(6.28318530717958647692f * 110.0f
                                             * static_cast<float>(i) / 48000.0f);
        germaniumAudio[static_cast<std::size_t>(i)] = sample;
        siliconAudio[static_cast<std::size_t>(i)] = sample;
    }

    ufx::FuzzDSP germanium, silicon;
    germanium.prepare(48000.0, 1);
    silicon.prepare(48000.0, 1);
    germanium.setParameters({ 38.0f, 0.55f, 0.0f, 1.0f, true,
                              ufx::FuzzDSP::TransistorModel::germanium });
    silicon.setParameters({ 38.0f, 0.55f, 0.0f, 1.0f, true,
                            ufx::FuzzDSP::TransistorModel::silicon });
    float* geChannels[] { germaniumAudio.data() };
    float* siChannels[] { siliconAudio.data() };
    germanium.processBlock(geChannels, 1, n);
    silicon.processBlock(siChannels, 1, n);

    double difference = 0.0;
    for (int i = 1024; i < n; ++i)
    {
        require(std::isfinite(germaniumAudio[static_cast<std::size_t>(i)])
                && std::isfinite(siliconAudio[static_cast<std::size_t>(i)]),
                "Both transistor models must remain finite");
        difference += std::abs(static_cast<double>(
            germaniumAudio[static_cast<std::size_t>(i)] - siliconAudio[static_cast<std::size_t>(i)]));
    }
    require(difference > 2.0, "Germanium and silicon must produce distinct circuit-inspired responses");
}

void testBigMuffVoiceAndToneAreDistinct()
{
    constexpr int n = 8192;
    std::vector<float> faceAudio(static_cast<std::size_t>(n));
    std::vector<float> muffDarkAudio(static_cast<std::size_t>(n));
    std::vector<float> muffBrightAudio(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
    {
        const float phase = 6.28318530717958647692f * 110.0f
                          * static_cast<float>(i) / 48000.0f;
        const float sample = 0.30f * std::sin(phase)
                           + 0.08f * std::sin(phase * 2.0f);
        faceAudio[static_cast<std::size_t>(i)] = sample;
        muffDarkAudio[static_cast<std::size_t>(i)] = sample;
        muffBrightAudio[static_cast<std::size_t>(i)] = sample;
    }

    ufx::FuzzDSP face, muffDark, muffBright;
    face.prepare(48000.0, 1);
    muffDark.prepare(48000.0, 1);
    muffBright.prepare(48000.0, 1);
    face.setParameters({ 40.0f, 0.55f, 0.0f, 1.0f, true,
                         ufx::FuzzDSP::TransistorModel::silicon });
    muffDark.setParameters({ 40.0f, 0.15f, 0.0f, 1.0f, true,
                             ufx::FuzzDSP::TransistorModel::germanium,
                             ufx::FuzzDSP::CircuitModel::bigMuff });
    muffBright.setParameters({ 40.0f, 0.90f, 0.0f, 1.0f, true,
                               ufx::FuzzDSP::TransistorModel::germanium,
                               ufx::FuzzDSP::CircuitModel::bigMuff });

    float* faceChannels[] { faceAudio.data() };
    float* darkChannels[] { muffDarkAudio.data() };
    float* brightChannels[] { muffBrightAudio.data() };
    face.processBlock(faceChannels, 1, n);
    muffDark.processBlock(darkChannels, 1, n);
    muffBright.processBlock(brightChannels, 1, n);

    double faceDifference = 0.0;
    double toneDifference = 0.0;
    for (int i = 1024; i < n; ++i)
    {
        const auto index = static_cast<std::size_t>(i);
        require(std::isfinite(faceAudio[index])
                && std::isfinite(muffDarkAudio[index])
                && std::isfinite(muffBrightAudio[index]),
                "All Fuzz circuit voices must remain finite");
        faceDifference += std::abs(static_cast<double>(faceAudio[index] - muffDarkAudio[index]));
        toneDifference += std::abs(static_cast<double>(muffDarkAudio[index] - muffBrightAudio[index]));
    }
    require(faceDifference > 2.0,
            "Big Muff circuit voice must differ from the Fuzz Face transistor voice");
    require(toneDifference > 0.5,
            "Big Muff tone control must change the circuit response");
}

void testTransistorSwitchCrossfadesSafely()
{
    ufx::FuzzDSP dsp;
    dsp.prepare(48000.0, 1);
    std::vector<float> audio(2048);
    for (int i = 0; i < static_cast<int>(audio.size()); ++i)
        audio[static_cast<std::size_t>(i)] = 0.35f * std::sin(6.28318530717958647692f
            * 220.0f * static_cast<float>(i) / 48000.0f);
    float* channels[] { audio.data() };
    dsp.setParameters({ 36.0f, 0.55f, 0.0f, 1.0f, true,
                        ufx::FuzzDSP::TransistorModel::germanium });
    dsp.processBlock(channels, 1, 512);
    dsp.setParameters({ 36.0f, 0.55f, 0.0f, 1.0f, true,
                        ufx::FuzzDSP::TransistorModel::silicon });
    dsp.processBlock(channels, 1, 1536);
    for (const auto sample : audio)
        require(std::isfinite(sample), "Switching transistor models must remain finite and click-safe");
}

void testGuitarVolumeCleansUpFuzz()
{
    constexpr int n = 8192;
    std::vector<float> quiet(static_cast<std::size_t>(n));
    std::vector<float> hot(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
    {
        const float phase = 6.28318530717958647692f * 110.0f
                         * static_cast<float>(i) / 48000.0f;
        quiet[static_cast<std::size_t>(i)] = 0.025f * std::sin(phase);
        hot[static_cast<std::size_t>(i)] = 0.25f * std::sin(phase);
    }

    ufx::FuzzDSP quietFuzz, hotFuzz;
    quietFuzz.prepare(48000.0, 1);
    hotFuzz.prepare(48000.0, 1);
    const ufx::FuzzDSP::Parameters settings {
        42.0f, 0.55f, 0.0f, 1.0f, true,
        ufx::FuzzDSP::TransistorModel::germanium
    };
    quietFuzz.setParameters(settings);
    hotFuzz.setParameters(settings);
    float* quietChannels[] { quiet.data() };
    float* hotChannels[] { hot.data() };
    quietFuzz.processBlock(quietChannels, 1, n);
    hotFuzz.processBlock(hotChannels, 1, n);

    double quietEnergy = 0.0, hotEnergy = 0.0;
    for (int i = 1024; i < n; ++i)
    {
        quietEnergy += static_cast<double>(quiet[static_cast<std::size_t>(i)])
                     * quiet[static_cast<std::size_t>(i)];
        hotEnergy += static_cast<double>(hot[static_cast<std::size_t>(i)])
                   * hot[static_cast<std::size_t>(i)];
    }
    const double count = static_cast<double>(n - 1024);
    const double quietRms = std::sqrt(quietEnergy / count);
    const double hotRms = std::sqrt(hotEnergy / count);
    const double quietInputRms = 0.025 / std::sqrt(2.0);
    const double hotInputRms = 0.25 / std::sqrt(2.0);
    const double quietGain = quietRms / quietInputRms;
    const double hotGain = hotRms / hotInputRms;
    require(quietGain > hotGain * 1.15,
            "Reducing guitar input level must clean up Fuzz Face clipping");
}

void testProcessingIsIndependentOfHostBlockSplits()
{
    constexpr int n = 4096;
    std::vector<float> wholeLeft(static_cast<std::size_t>(n));
    std::vector<float> wholeRight(static_cast<std::size_t>(n));
    std::vector<float> splitLeft(static_cast<std::size_t>(n));
    std::vector<float> splitRight(static_cast<std::size_t>(n));

    for (int i = 0; i < n; ++i)
    {
        const float phase = 6.28318530717958647692f * 196.0f
                          * static_cast<float>(i) / 48000.0f;
        const float left = 0.31f * std::sin(phase);
        const float right = 0.22f * std::sin(phase * 1.503f + 0.2f);
        wholeLeft[static_cast<std::size_t>(i)] = splitLeft[static_cast<std::size_t>(i)] = left;
        wholeRight[static_cast<std::size_t>(i)] = splitRight[static_cast<std::size_t>(i)] = right;
    }

    ufx::FuzzDSP whole, split;
    whole.prepare(48000.0, 2);
    split.prepare(48000.0, 2);
    const ufx::FuzzDSP::Parameters settings {
        39.0f, 0.55f, -1.5f, 1.0f, true,
        ufx::FuzzDSP::TransistorModel::silicon
    };
    whole.setParameters(settings);
    split.setParameters(settings);

    float* wholeChannels[] { wholeLeft.data(), wholeRight.data() };
    whole.processBlock(wholeChannels, 2, n);

    constexpr int chunks[] { 127, 256, 511, 64, 1024, 333, 700, 1081 };
    int offset = 0;
    for (const int chunk : chunks)
    {
        require(offset + chunk <= n, "Chunk test must remain within the prepared buffer");
        float* splitChannels[] {
            splitLeft.data() + offset,
            splitRight.data() + offset
        };
        split.processBlock(splitChannels, 2, chunk);
        offset += chunk;
    }
    require(offset == n, "Chunk test must cover the complete audio buffer");

    for (int i = 0; i < n; ++i)
    {
        require(std::abs(wholeLeft[static_cast<std::size_t>(i)]
                         - splitLeft[static_cast<std::size_t>(i)]) < 1.0e-6f,
                "Left Fuzz output must not depend on host block splitting");
        require(std::abs(wholeRight[static_cast<std::size_t>(i)]
                         - splitRight[static_cast<std::size_t>(i)]) < 1.0e-6f,
                "Right Fuzz output must not depend on host block splitting");
    }
}

void testTwoFuzzInstancesKeepIndependentSignalHistory()
{
    constexpr int n = 4096;
    std::vector<float> firstAudio(static_cast<std::size_t>(n));
    std::vector<float> secondAudio(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
    {
        const float phase = 6.28318530717958647692f * 110.0f
                          * static_cast<float>(i) / 48000.0f;
        firstAudio[static_cast<std::size_t>(i)] = 0.30f * std::sin(phase);
        secondAudio[static_cast<std::size_t>(i)] = 0.08f * std::sin(phase * 1.37f + 0.4f);
    }

    ufx::FuzzDSP first, second;
    first.prepare(48000.0, 1);
    second.prepare(48000.0, 1);
    first.setParameters({ 42.0f, 0.55f, -3.0f, 1.0f, true,
                          ufx::FuzzDSP::TransistorModel::germanium });
    second.setParameters({ 18.0f, 0.55f, 2.0f, 1.0f, true,
                           ufx::FuzzDSP::TransistorModel::silicon });

    float* firstChannels[] { firstAudio.data() };
    float* secondChannels[] { secondAudio.data() };
    // Interleave processing as two chain slots would be scheduled. Each DSP
    // must retain only its own filter, envelope, feedback and smoothing state.
    for (int offset = 0; offset < n; offset += 256)
    {
        first.processBlock(firstChannels, 1, 256);
        second.processBlock(secondChannels, 1, 256);
    }

    double firstEnergy = 0.0;
    double secondEnergy = 0.0;
    for (int i = 1024; i < n; ++i)
    {
        const float a = firstAudio[static_cast<std::size_t>(i)];
        const float b = secondAudio[static_cast<std::size_t>(i)];
        require(std::isfinite(a) && std::isfinite(b),
                "Independent Fuzz instances must both remain finite");
        firstEnergy += static_cast<double>(a) * a;
        secondEnergy += static_cast<double>(b) * b;
    }
    require(std::abs(firstEnergy - secondEnergy) > 1.0,
            "Separate Fuzz instances must retain independent settings and signal history");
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
    testFuzzRespondsAtQuietGuitarInputLevels();
    testInvalidValuesCannotPropagateNan();
    testStereoChannelsRemainIndependent();
    testFuzzAndVolumeControlsChangeTheSignal();
    testGermaniumAndSiliconHaveDistinctVoices();
    testBigMuffVoiceAndToneAreDistinct();
    testTransistorSwitchCrossfadesSafely();
    testGuitarVolumeCleansUpFuzz();
    testProcessingIsIndependentOfHostBlockSplits();
    testSilenceRemainsSilent();
    testTwoFuzzInstancesKeepIndependentSignalHistory();

    std::cout << "All Fuzz DSP tests passed.\n";
    return EXIT_SUCCESS;
}

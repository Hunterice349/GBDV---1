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

void testDisabledPedalBypassesAllPostMixProcessing()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(48000.0, 1);
    ufx::OverdriveDSP::Parameters p;
    p.driveDb = 24.0f; p.tone = 0.5f; p.levelDb = 8.0f;
    p.mix = 0.0f; p.enabled = false; p.bassDb = 12.0f; p.trebleDb = -12.0f;
    p.boostEnabled = true; p.boostDb = 18.0f; p.boostPre = true;
    dsp.setParameters(p);
    std::vector<float> audio(2048, 0.125f);
    float* channels[] { audio.data() };
    dsp.processBlock(channels, 1, static_cast<int>(audio.size()));
    // Bypass is intentionally smoothed over 20 ms. Verify the settled
    // output, not the transition samples at the start of the block.
    for (std::size_t i = 1200; i < audio.size(); ++i)
        require(std::abs(audio[i] - 0.125f) < 1.0e-6f,
            "Settled pedal bypass must bypass post-mix EQ, boost and output gain");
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

void testStereoChannelsDoNotLeakIntoEachOther()
{
    ufx::OverdriveDSP dsp;
    dsp.prepare(48000.0, 2);
    dsp.setParameters({ 28.0f, 0.7f, 0.0f, 1.0f, true });
    std::vector<float> left(2048, 0.4f), right(2048, 0.0f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));
    for (const auto sample : right)
        require(std::abs(sample) < 1.0e-7f,
                "Overdrive must not leak the left channel into the right channel");
}

void testDriveAndToneControlsProduceDistinctResponses()
{
    constexpr int n = 4096;
    std::vector<float> lowDrive(n), highDrive(n), darkTone(n), brightTone(n);
    for (int i = 0; i < n; ++i)
    {
        const float sample = 0.28f * std::sin(2.0f * 3.14159265f * 220.0f
            * static_cast<float>(i) / 48000.0f);
        lowDrive[static_cast<std::size_t>(i)] = highDrive[static_cast<std::size_t>(i)] = sample;
        darkTone[static_cast<std::size_t>(i)] = brightTone[static_cast<std::size_t>(i)] = sample;
    }
    ufx::OverdriveDSP a, b, c, d;
    for (auto* dsp : { &a, &b, &c, &d }) dsp->prepare(48000.0, 1);
    a.setParameters({ 6.0f, 0.65f, 0.0f, 1.0f, true });
    b.setParameters({ 36.0f, 0.65f, 0.0f, 1.0f, true });
    c.setParameters({ 24.0f, 0.0f, 0.0f, 1.0f, true });
    d.setParameters({ 24.0f, 1.0f, 0.0f, 1.0f, true });
    float* ap[] { lowDrive.data() }; float* bp[] { highDrive.data() };
    float* cp[] { darkTone.data() }; float* dp[] { brightTone.data() };
    a.processBlock(ap, 1, n); b.processBlock(bp, 1, n);
    c.processBlock(cp, 1, n); d.processBlock(dp, 1, n);
    double driveDifference = 0.0, toneDifference = 0.0;
    for (int i = 1024; i < n; ++i)
    {
        driveDifference += std::abs(static_cast<double>(lowDrive[static_cast<std::size_t>(i)]
                                                        - highDrive[static_cast<std::size_t>(i)]));
        toneDifference += std::abs(static_cast<double>(darkTone[static_cast<std::size_t>(i)]
                                                       - brightTone[static_cast<std::size_t>(i)]));
    }
    require(driveDifference > 1.0, "Drive knob must alter the nonlinear response");
    require(toneDifference > 0.1, "Tone knob must alter the filtered response");
}

void testPostClipBassAndTrebleShapeTheWetSignal()
{
    constexpr int n = 4096;
    std::vector<float> flat(n), shaped(n);
    for (int i = 0; i < n; ++i)
        flat[static_cast<std::size_t>(i)] = shaped[static_cast<std::size_t>(i)]
            = 0.25f * std::sin(2.0f * 3.14159265f * 120.0f
                * static_cast<float>(i) / 48000.0f);
    ufx::OverdriveDSP clean, eq;
    clean.prepare(48000.0, 1); eq.prepare(48000.0, 1);
    ufx::OverdriveDSP::Parameters a;
    a.driveDb = 24.0f; a.tone = 0.65f; a.levelDb = 0.0f;
    a.mix = 1.0f; a.enabled = true;
    auto b = a; b.bassDb = 9.0f; b.trebleDb = -6.0f;
    clean.setParameters(a); eq.setParameters(b);
    float* ca[] { flat.data() }; float* ea[] { shaped.data() };
    clean.processBlock(ca, 1, n); eq.processBlock(ea, 1, n);
    double difference = 0.0;
    for (int i = 1024; i < n; ++i)
        difference += std::abs(static_cast<double>(
            flat[static_cast<std::size_t>(i)] - shaped[static_cast<std::size_t>(i)]));
    require(difference > 1.0,
        "Post-clipping Bass/Treble shelves must shape the wet signal");
}

void testBodyAndPresenceControlsProduceDistinctResponses()
{
    constexpr int n = 8192;
    std::vector<float> flat(n), body(n), presence(n);
    for (int i = 0; i < n; ++i)
    {
        const float sample = 0.28f * std::sin(2.0f * 3.14159265f * 320.0f
            * static_cast<float>(i) / 48000.0f);
        flat[static_cast<std::size_t>(i)] = sample;
        body[static_cast<std::size_t>(i)] = sample;
        presence[static_cast<std::size_t>(i)] = sample;
    }

    ufx::OverdriveDSP reference, bodyDSP, presenceDSP;
    reference.prepare(48000.0, 1);
    bodyDSP.prepare(48000.0, 1);
    presenceDSP.prepare(48000.0, 1);
    ufx::OverdriveDSP::Parameters neutral;
    neutral.driveDb = 24.0f; neutral.tone = 0.65f;
    neutral.levelDb = 0.0f; neutral.mix = 1.0f; neutral.enabled = true;
    auto bodyParams = neutral; bodyParams.bodyDb = 10.0f;
    auto presenceParams = neutral; presenceParams.presenceDb = 10.0f;
    reference.setParameters(neutral);
    bodyDSP.setParameters(bodyParams);
    presenceDSP.setParameters(presenceParams);
    float* refChannels[] { flat.data() };
    float* bodyChannels[] { body.data() };
    float* presenceChannels[] { presence.data() };
    reference.processBlock(refChannels, 1, n);
    bodyDSP.processBlock(bodyChannels, 1, n);
    presenceDSP.processBlock(presenceChannels, 1, n);

    double bodyDifference = 0.0;
    double presenceDifference = 0.0;
    for (int i = 2048; i < n; ++i)
    {
        bodyDifference += std::abs(static_cast<double>(
            body[static_cast<std::size_t>(i)] - flat[static_cast<std::size_t>(i)]));
        presenceDifference += std::abs(static_cast<double>(
            presence[static_cast<std::size_t>(i)] - flat[static_cast<std::size_t>(i)]));
        require(std::isfinite(body[static_cast<std::size_t>(i)])
                && std::isfinite(presence[static_cast<std::size_t>(i)]),
                "Body and Presence controls must remain finite");
    }
    require(bodyDifference > 0.1, "Body knob must change the low-mid response");
    require(presenceDifference > 0.01, "Presence knob must change the upper-mid response");
}

void testBoostPreAndPostClippingRoutesAreDistinct()
{
    constexpr int n = 4096;
    std::vector<float> pre(n), post(n);
    for (int i = 0; i < n; ++i)
        pre[static_cast<std::size_t>(i)] = post[static_cast<std::size_t>(i)]
            = 0.2f * std::sin(2.0f * 3.14159265f * 330.0f
                * static_cast<float>(i) / 48000.0f);
    ufx::OverdriveDSP a, b;
    a.prepare(48000.0, 1); b.prepare(48000.0, 1);
    ufx::OverdriveDSP::Parameters pa;
    pa.driveDb = 24.0f; pa.tone = 0.65f; pa.levelDb = 0.0f;
    pa.mix = 1.0f; pa.enabled = true; pa.boostDb = 12.0f;
    pa.boostEnabled = true; pa.boostPre = true;
    auto pb = pa; pb.boostPre = false;
    a.setParameters(pa); b.setParameters(pb);
    float* ap[] { pre.data() }; float* bp[] { post.data() };
    a.processBlock(ap, 1, n); b.processBlock(bp, 1, n);
    double difference = 0.0;
    for (int i = 1024; i < n; ++i)
        difference += std::abs(static_cast<double>(
            pre[static_cast<std::size_t>(i)] - post[static_cast<std::size_t>(i)]));
    require(difference > 0.1,
        "Pre-clipping and post-clipping boost modes must sound different");
}

void testEmpressBoostSupportsThirtyDecibels()
{
    constexpr int n = 4096;
    std::vector<float> unboosted(static_cast<std::size_t>(n));
    std::vector<float> boosted(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
    {
        const float sample = 0.001f * std::sin(2.0f * 3.14159265f * 440.0f
            * static_cast<float>(i) / 48000.0f);
        unboosted[static_cast<std::size_t>(i)] = sample;
        boosted[static_cast<std::size_t>(i)] = sample;
    }

    ufx::OverdriveDSP clean, boost;
    clean.prepare(48000.0, 1);
    boost.prepare(48000.0, 1);
    ufx::OverdriveDSP::Parameters cleanSettings;
    cleanSettings.driveDb = 0.0f;
    cleanSettings.mix = 1.0f;
    cleanSettings.enabled = true;
    auto boostSettings = cleanSettings;
    boostSettings.boostDb = 30.0f;
    boostSettings.boostEnabled = true;
    boostSettings.boostPre = false;
    clean.setParameters(cleanSettings);
    boost.setParameters(boostSettings);

    float* cleanChannels[] { unboosted.data() };
    float* boostChannels[] { boosted.data() };
    clean.processBlock(cleanChannels, 1, n);
    boost.processBlock(boostChannels, 1, n);

    double cleanEnergy = 0.0;
    double boostEnergy = 0.0;
    for (int i = 1200; i < n; ++i)
    {
        const auto index = static_cast<std::size_t>(i);
        require(std::isfinite(unboosted[index]) && std::isfinite(boosted[index]),
                "Thirty-decibel boost must remain finite");
        cleanEnergy += static_cast<double>(unboosted[index]) * unboosted[index];
        boostEnergy += static_cast<double>(boosted[index]) * boosted[index];
    }
    require(boostEnergy > cleanEnergy * 400.0,
            "Empress Drive post-clipping boost must support the full 30 dB range");
}

void testProcessingIsIndependentOfHostBlockSplits()
{
    constexpr int n = 4096;
    std::vector<float> whole(static_cast<std::size_t>(n));
    std::vector<float> split(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i)
        whole[static_cast<std::size_t>(i)] = split[static_cast<std::size_t>(i)]
            = 0.31f * std::sin(2.0f * 3.14159265f * 196.0f
                * static_cast<float>(i) / 48000.0f);
    ufx::OverdriveDSP wholeDsp, splitDsp;
    wholeDsp.prepare(48000.0, 1); splitDsp.prepare(48000.0, 1);
    const ufx::OverdriveDSP::Parameters settings { 25.0f, 0.72f, -1.0f, 1.0f, true };
    wholeDsp.setParameters(settings); splitDsp.setParameters(settings);
    float* wholeChannels[] { whole.data() };
    wholeDsp.processBlock(wholeChannels, 1, n);
    constexpr int chunks[] { 127, 256, 511, 64, 1024, 333, 700, 1081 };
    int offset = 0;
    for (const int chunk : chunks)
    {
        float* splitChannels[] { split.data() + offset };
        splitDsp.processBlock(splitChannels, 1, chunk);
        offset += chunk;
    }
    require(offset == n, "Chunk test must cover the entire signal");
    for (int i = 0; i < n; ++i)
        require(std::abs(whole[static_cast<std::size_t>(i)]
                         - split[static_cast<std::size_t>(i)]) < 1.0e-6f,
                "Overdrive output must not depend on host block boundaries");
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
    testDisabledPedalBypassesAllPostMixProcessing();
    testDriveChangesSignalAndRemainsFinite();
    testInvalidInputCannotPropagateNan();
    testEmpressDriveControlsRemainFinite();
    testSilentInputRemainsSilent();
    testStereoChannelsDoNotLeakIntoEachOther();
    testDriveAndToneControlsProduceDistinctResponses();
    testPostClipBassAndTrebleShapeTheWetSignal();
    testBodyAndPresenceControlsProduceDistinctResponses();
        testBoostPreAndPostClippingRoutesAreDistinct();
    testEmpressBoostSupportsThirtyDecibels();
    testProcessingIsIndependentOfHostBlockSplits();

    std::cout << "All Overdrive DSP tests passed.\n";
    return EXIT_SUCCESS;
}

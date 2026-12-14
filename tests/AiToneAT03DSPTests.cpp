#include "FX/AiToneAT03DSP.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>
namespace
{
void require(bool ok,const char* msg){if(!ok){std::cerr<<"FAILED: "<<msg<<'\n';std::exit(EXIT_FAILURE);}}
std::vector<float> makeInput(int n,double sr,float scale)
{
    std::vector<float> x(static_cast<std::size_t>(n));
    for(int i=0;i<n;++i)x[static_cast<std::size_t>(i)]=static_cast<float>(static_cast<double>(scale)*std::sin(6.28318530718*220.0*static_cast<double>(i)/sr));
    return x;
}
void testAllModes()
{
    constexpr int n=24000; constexpr double sr=48000.0;
    for(int mode=0;mode<11;++mode)
    {
        ufx::AiToneAT03DSP fx;fx.prepare(sr,2);
        ufx::AiToneAT03DSP::Parameters p;p.speed=2.2f;p.depth=.8f;p.control=.65f;
        p.mode=static_cast<ufx::AiToneAT03DSP::Mode>(mode);p.routing=ufx::AiToneAT03DSP::Routing::serial;p.enabled=true;fx.setParameters(p);
        std::array<std::vector<float>,2> x{makeInput(n,sr,.3f),makeInput(n,sr,.24f)};
        const auto dry=x;
        float* ch[]{x[0].data(),x[1].data()};fx.processBlock(ch,2,n);
        float diff=0.0f;
        for(int c=0;c<2;++c)for(int i=0;i<n;++i){const float v=x[c][static_cast<std::size_t>(i)];require(std::isfinite(v),"finite output in every AT-03 mode");require(std::abs(v)<=8.0f,"bounded output");diff=std::max(diff,std::abs(v-dry[c][static_cast<std::size_t>(i)]));}
        require(diff>1.0e-5f,"every AT-03 mode must alter the test signal");
        // Bypass must pass its current input unchanged. Do not compare against the
        // original dry buffer after the enabled pass has already modified x.
        p.enabled=false;fx.setParameters(p);
        std::array<std::vector<float>,2> bypassInput{
            makeInput(n,sr,.3f), makeInput(n,sr,.24f)};
        const auto bypassReference=bypassInput;
        float* bypassChannels[]{bypassInput[0].data(),bypassInput[1].data()};
        fx.processBlock(bypassChannels,2,n);
        // Bypass is click-free: it reaches exact dry transparency after the
        // 20 ms transition ramp, rather than switching abruptly at a block edge.
        const int settledStart = static_cast<int>(sr * 0.025);
        for(int c=0;c<2;++c)for(int i=settledStart;i<n;++i)
            require(std::abs(bypassInput[c][static_cast<std::size_t>(i)]-
                             bypassReference[c][static_cast<std::size_t>(i)])<1.0e-6f,
                    "bypass settles to transparent dry signal");
    }
}
void testBlockBoundaryContinuity()
{
    constexpr int n=8192;constexpr double sr=44100.0;
    for(int mode=0;mode<11;++mode)
    {
        ufx::AiToneAT03DSP whole,split;whole.prepare(sr,2);split.prepare(sr,2);
        ufx::AiToneAT03DSP::Parameters p;p.speed=3.1f;p.depth=.72f;p.control=.4f;p.mode=static_cast<ufx::AiToneAT03DSP::Mode>(mode);p.enabled=true;
        whole.setParameters(p);split.setParameters(p);
        std::array<std::vector<float>,2> a{makeInput(n,sr,.2f),makeInput(n,sr,.17f)},b=a;
        float* ac[]{a[0].data(),a[1].data()};
        whole.processBlock(ac,2,n);
        // Each host block starts at its own offset in the same backing buffers.
        float* bc0[]{b[0].data(),b[1].data()};
        float* bc1[]{b[0].data()+1024,b[1].data()+1024};
        float* bc2[]{b[0].data()+3072,b[1].data()+3072};
        split.processBlock(bc0,2,1024);
        split.processBlock(bc1,2,2048);
        split.processBlock(bc2,2,n-3072);
        for(int c=0;c<2;++c)for(int i=0;i<n;++i)require(std::abs(a[c][static_cast<std::size_t>(i)]-b[c][static_cast<std::size_t>(i)])<2.0e-5f,"DSP state must remain continuous across host blocks");
    }
}
void testSampleRateAndNonFiniteSafety()
{
    constexpr std::array<double, 6> rates { 8000.0, 44100.0, 48000.0, 96000.0, 192000.0, 384000.0 };
    for (const double sr : rates)
    {
        for (int mode = 0; mode < 11; ++mode)
        {
            ufx::AiToneAT03DSP fx;
            fx.prepare(sr, 2);
            ufx::AiToneAT03DSP::Parameters p;
            p.speed = 19.5f;
            p.depth = 1.0f;
            p.control = 1.0f;
            p.mode = static_cast<ufx::AiToneAT03DSP::Mode>(mode);
            p.routing = ufx::AiToneAT03DSP::Routing::parallel;
            p.enabled = true;
            fx.setParameters(p);
            std::array<std::vector<float>, 2> x {
                makeInput(4096, sr, 0.95f), makeInput(4096, sr, 0.85f)
            };
            x[0][31] = std::numeric_limits<float>::quiet_NaN();
            x[0][127] = std::numeric_limits<float>::infinity();
            x[1][255] = -std::numeric_limits<float>::infinity();
            float* channels[] { x[0].data(), x[1].data() };
            fx.processBlock(channels, 2, 4096);
            for (const auto& channel : x)
                for (const float sample : channel)
                    require(std::isfinite(sample) && std::abs(sample) <= 8.0f,
                            "all sample rates and extreme inputs remain finite and bounded");
        }
    }
}

void testModeSwitchAndBypassTransitions()
{
    constexpr double sr = 48000.0;
    ufx::AiToneAT03DSP fx;
    fx.prepare(sr, 2);
    ufx::AiToneAT03DSP::Parameters p;
    p.mode = ufx::AiToneAT03DSP::Mode::chorus;
    p.enabled = true;
    fx.setParameters(p);
    auto first = makeInput(4096, sr, 0.25f);
    float* firstChannels[] { first.data() };
    fx.processBlock(firstChannels, 1, 4096);

    p.mode = ufx::AiToneAT03DSP::Mode::ring;
    fx.setParameters(p);
    auto second = makeInput(4096, sr, 0.25f);
    float* secondChannels[] { second.data() };
    fx.processBlock(secondChannels, 1, 4096);
    for (const float sample : second)
        require(std::isfinite(sample) && std::abs(sample) <= 8.0f,
                "mode transition remains finite and bounded");

    p.enabled = false;
    fx.setParameters(p);
    auto bypass = makeInput(4096, sr, 0.25f);
    const auto reference = bypass;
    float* bypassChannels[] { bypass.data() };
    fx.processBlock(bypassChannels, 1, 4096);
    for (int i = static_cast<int>(sr * 0.025); i < 4096; ++i)
        require(std::abs(bypass[static_cast<std::size_t>(i)] -
                         reference[static_cast<std::size_t>(i)]) < 1.0e-6f,
                "bypass transition settles to dry");

    p.enabled = true;
    fx.setParameters(p);
    auto reenabled = makeInput(4096, sr, 0.25f);
    float* reenabledChannels[] { reenabled.data() };
    fx.processBlock(reenabledChannels, 1, 4096);
    for (const float sample : reenabled)
        require(std::isfinite(sample) && std::abs(sample) <= 8.0f,
                "re-enable transition remains finite and bounded");
}

void testMonoAndParallel()
{
    ufx::AiToneAT03DSP fx;fx.prepare(44100.0,1);
    ufx::AiToneAT03DSP::Parameters p;p.mode=ufx::AiToneAT03DSP::Mode::ring;p.routing=ufx::AiToneAT03DSP::Routing::parallel;p.enabled=true;fx.setParameters(p);
    auto x=makeInput(2048,44100.0,.25f);float* ch[]{x.data()};fx.processBlock(ch,1,static_cast<int>(x.size()));
    for(float v:x)require(std::isfinite(v),"mono parallel output finite");
}
}
int main(){testAllModes();testBlockBoundaryContinuity();testSampleRateAndNonFiniteSafety();testModeSwitchAndBypassTransitions();testMonoAndParallel();std::cout<<"AiTone AT-03 DSP safety tests passed.\n";return EXIT_SUCCESS;}

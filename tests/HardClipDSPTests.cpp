#include "FX/HardClipDSP.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>
namespace
{
void require(bool ok,const char* message)
{ if(!ok){std::cerr<<"FAILED: "<<message<<'\n';std::exit(EXIT_FAILURE);} }
void testSymmetricThreshold()
{
    ufx::HardClipDSP dsp; dsp.prepare(48000.0,1);
    dsp.setParameters({0.0f,0.5f,0.0f,1.0f,true});
    std::vector<float> audio(4096,0.9f); float* channels[]{audio.data()};
    dsp.processBlock(channels,1,static_cast<int>(audio.size()));
    for(std::size_t i=2048;i<audio.size();++i)
        require(std::abs(audio[i]-0.5f)<1.0e-5f,"Positive peak clips at threshold");
    std::fill(audio.begin(),audio.end(),-0.9f); dsp.reset();
    dsp.setParameters({0.0f,0.5f,0.0f,1.0f,true});
    dsp.processBlock(channels,1,static_cast<int>(audio.size()));
    for(std::size_t i=2048;i<audio.size();++i)
        require(std::abs(audio[i]+0.5f)<1.0e-5f,"Negative peak clips symmetrically");
}
void testDryMix()
{
    ufx::HardClipDSP dsp; dsp.prepare(44100.0,1);
    dsp.setParameters({36.0f,0.1f,12.0f,0.0f,true});
    std::vector<float> audio(4096,0.25f); float* channels[]{audio.data()};
    dsp.processBlock(channels,1,static_cast<int>(audio.size()));
    for(std::size_t i=2048;i<audio.size();++i)
        require(std::abs(audio[i]-0.25f)<1.0e-6f,"Mix zero passes dry signal");
}
void testInputGain()
{
    ufx::HardClipDSP dsp; dsp.prepare(96000.0,1);
    dsp.setParameters({12.0f,0.5f,0.0f,1.0f,true});
    std::vector<float> audio(4096,0.25f); float* channels[]{audio.data()};
    dsp.processBlock(channels,1,static_cast<int>(audio.size()));
    require(std::abs(audio.back()-0.5f)<1.0e-4f,"Input gain drives signal into clipper");
}
void testBypassStereo()
{
    ufx::HardClipDSP dsp; dsp.prepare(48000.0,2);
    dsp.setParameters({30.0f,0.1f,12.0f,1.0f,false});
    std::vector<float> left(4096,0.3f),right(4096,-0.3f);
    float* channels[]{left.data(),right.data()};
    dsp.processBlock(channels,2,static_cast<int>(left.size()));
    require(std::abs(left.back()-0.3f)<1.0e-6f,"Bypass passes left dry");
    require(std::abs(right.back()+0.3f)<1.0e-6f,"Bypass passes right dry");
}
void testInvalidValues()
{
    ufx::HardClipDSP dsp; dsp.prepare(192000.0,2);
    dsp.setParameters({std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),-1000.0f,4.0f,true});
    std::vector<float> left{std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),1.0e30f,-1.0e30f};
    auto right=left; float* channels[]{left.data(),right.data()};
    dsp.processBlock(channels,2,static_cast<int>(left.size()));
    for(float v:left) require(std::isfinite(v),"Left output stays finite");
    for(float v:right) require(std::isfinite(v),"Right output stays finite");
}
}
void testExtremeSampleRateIsBounded()
{
    ufx::HardClipDSP dsp;
    dsp.prepare(1.0e300, 2);
    dsp.setParameters({ 12.0f, 0.6f, 0.0f, 1.0f, true });
    std::vector<float> left(512, 0.4f), right(512, -0.4f);
    float* channels[] { left.data(), right.data() };
    dsp.processBlock(channels, 2, static_cast<int>(left.size()));
    for (const auto sample : left)
        require(std::isfinite(sample), "Extreme sample rate must not destabilise Hard Clip");
    for (const auto sample : right)
        require(std::isfinite(sample), "Extreme sample rate must not destabilise stereo Hard Clip");
}

int main()
{
    testExtremeSampleRateIsBounded();

    testSymmetricThreshold(); testDryMix(); testInputGain(); testBypassStereo(); testInvalidValues();
    std::cout<<"All Hard Clip DSP tests passed.\n"; return EXIT_SUCCESS;
}

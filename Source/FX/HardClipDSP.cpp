#include "HardClipDSP.h"
#include <algorithm>
#include <cmath>
namespace ufx
{
namespace
{
constexpr float maximumSafeOutput = 16.0f;
float clampFinite(float value,float low,float high,float fallback) noexcept
{ return std::isfinite(value) ? std::clamp(value,low,high) : fallback; }
float finiteOrZero(float value) noexcept
{ return std::isfinite(value) ? value : 0.0f; }
}
void HardClipDSP::SmoothedValue::reset(float value) noexcept
{ current=target=value; step=0.0f; samplesRemaining=0; }
void HardClipDSP::SmoothedValue::setTarget(float value,int rampSamples) noexcept
{
    if(std::abs(value-target)<1.0e-6f) return;
    target=value; samplesRemaining=std::max(1,rampSamples);
    step=(target-current)/static_cast<float>(samplesRemaining);
}
float HardClipDSP::SmoothedValue::next() noexcept
{
    if(samplesRemaining>0){current+=step;if(--samplesRemaining==0)current=target;}
    return current;
}
float HardClipDSP::decibelsToGain(float db) noexcept
{ return std::pow(10.0f,db*0.05f); }
void HardClipDSP::prepare(double sampleRate,int maximumChannels) noexcept
{
    const auto safeRate=std::isfinite(sampleRate)&&sampleRate>=8000.0
        ? std::min(sampleRate,384000.0):44100.0;
    channelLimit=std::clamp(maximumChannels,1,2);
    rampLength=std::max(1,static_cast<int>(std::round(safeRate*0.02)));
    reset();
}
void HardClipDSP::reset() noexcept
{
    inputGain.reset(1.0f); clipThreshold.reset(0.75f);
    outputGain.reset(1.0f); wetMix.reset(0.0f);
}
void HardClipDSP::setParameters(const Parameters& p) noexcept
{
    const auto inputDb=clampFinite(p.inputGainDb,0.0f,36.0f,0.0f);
    const auto threshold=clampFinite(p.threshold,0.05f,1.0f,0.75f);
    const auto levelDb=clampFinite(p.levelDb,-24.0f,12.0f,0.0f);
    const auto mix=clampFinite(p.mix,0.0f,1.0f,1.0f);
    inputGain.setTarget(decibelsToGain(inputDb),rampLength);
    clipThreshold.setTarget(threshold,rampLength);
    outputGain.setTarget(decibelsToGain(levelDb),rampLength);
    wetMix.setTarget(p.enabled?mix:0.0f,rampLength);
}
void HardClipDSP::processBlock(float* const* channels,int numChannels,int numSamples) noexcept
{
    if(channels==nullptr||numChannels<=0||numSamples<=0) return;
    const auto count=std::min(numChannels,channelLimit);
    for(int i=0;i<numSamples;++i)
    {
        const auto gain=inputGain.next(), threshold=clipThreshold.next();
        const auto level=outputGain.next(), mix=wetMix.next();
        for(int ch=0;ch<count;++ch)
        {
            if(channels[ch]==nullptr) continue;
            const auto dry=finiteOrZero(channels[ch][i]);
            const auto clipped=std::clamp(dry*gain,-threshold,threshold);
            const auto wet=clipped*level;
            const auto output=dry+(wet-dry)*mix;
            channels[ch][i]=std::isfinite(output)
                ? std::clamp(output,-maximumSafeOutput,maximumSafeOutput):0.0f;
        }
    }
    for(int ch=count;ch<numChannels;++ch)
        if(channels[ch]!=nullptr) std::fill_n(channels[ch],numSamples,0.0f);
}
} // namespace ufx

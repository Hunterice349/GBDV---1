#include "AiToneAT03DSP.h"
#include <algorithm>
#include <cmath>

namespace ufx
{
namespace { constexpr double pi = 3.14159265358979323846; constexpr double twoPi = 2.0 * pi; constexpr float limit = 8.0f; }

float AiToneAT03DSP::finiteClamp(float v, float lo, float hi, float fallback) noexcept
{ return std::isfinite(v) ? std::clamp(v, lo, hi) : fallback; }

void AiToneAT03DSP::prepare(double sr, int channels)
{
    sampleRateHz = std::isfinite(sr) ? std::clamp(sr, 8000.0, 384000.0) : 44100.0;
    channelLimit = std::clamp(channels, 1, 2);
    rampSamples = std::max(1, static_cast<int>(sampleRateHz * 0.02));
    const auto length = static_cast<std::size_t>(std::ceil(sampleRateHz * 0.04)) + 8u;
    for (auto& ch : delay) ch.assign(length, 0.0f);
    reset();
    speed = targetSpeed = 0.8f; depth = targetDepth = 0.5f; control = targetControl = 0.5f;
}
void AiToneAT03DSP::reset() noexcept
{
    for (auto& ch : delay) std::fill(ch.begin(), ch.end(), 0.0f);
    allpass = {}; lowpass = {}; envelope = {}; previousWet = {}; heldSample = {};
    writeIndex = 0; sampleCounter = 0; phase = rotaryPhase = 0.0; remaining = 0;
    effectBlend = effectBlendTarget = 1.0f;
    effectBlendStep = 0.0f;
    effectBlendRemaining = 0;
    restartBlendAfterFade = false;
}
void AiToneAT03DSP::setParameters(const Parameters& p) noexcept
{
    const bool modeOrRoutingChanged = p.mode != current.mode || p.routing != current.routing;
    const bool wasEnabled = current.enabled;
    current = p;

    const auto rampEffectBlend = [this](float target)
    {
        effectBlendTarget = target;
        effectBlendRemaining = rampSamples;
        effectBlendStep = (effectBlendTarget - effectBlend)
            / static_cast<float>(effectBlendRemaining);
    };

    if (!p.enabled)
    {
        restartBlendAfterFade = false;
        if (effectBlendTarget != 0.0f)
            rampEffectBlend(0.0f);
    }
    else if (modeOrRoutingChanged && wasEnabled)
    {
        // Fade to dry before exposing a different algorithm/routing topology.
        restartBlendAfterFade = true;
        rampEffectBlend(0.0f);
    }
    else if (!wasEnabled || modeOrRoutingChanged)
    {
        restartBlendAfterFade = false;
        rampEffectBlend(1.0f);
    }

    const float s = finiteClamp(p.speed, 0.05f, 20.0f, 0.8f);
    const float d = finiteClamp(p.depth, 0.0f, 1.0f, 0.5f);
    const float c = finiteClamp(p.control, 0.0f, 1.0f, 0.5f);
    if (std::abs(s-targetSpeed)>1e-5f || std::abs(d-targetDepth)>1e-5f || std::abs(c-targetControl)>1e-5f)
    {
        targetSpeed=s; targetDepth=d; targetControl=c; remaining=rampSamples;
        speedStep=(targetSpeed-speed)/static_cast<float>(remaining);
        depthStep=(targetDepth-depth)/static_cast<float>(remaining);
        controlStep=(targetControl-control)/static_cast<float>(remaining);
    }
}
float AiToneAT03DSP::readDelay(int ch, double samples) const noexcept
{
    const auto& b=delay[static_cast<std::size_t>(ch)];
    if (b.size()<4u) return 0.0f;
    const int size=static_cast<int>(b.size());
    const double pos=static_cast<double>(writeIndex)-std::clamp(samples,1.0,static_cast<double>(size-3));
    double wrapped=std::fmod(pos,static_cast<double>(size)); if(wrapped<0.0) wrapped+=size;
    const int i0=static_cast<int>(wrapped), i1=(i0+1)%size;
    const float frac=static_cast<float>(wrapped-std::floor(wrapped));
    return b[static_cast<std::size_t>(i0)]*(1.0f-frac)+b[static_cast<std::size_t>(i1)]*frac;
}
void AiToneAT03DSP::writeDelay(int ch,float v) noexcept
{
    auto& b=delay[static_cast<std::size_t>(ch)];
    if(!b.empty()) b[static_cast<std::size_t>(writeIndex)]=finiteClamp(v,-limit,limit,0.0f);
}
void AiToneAT03DSP::processBlock(float* const* channels,int numChannels,int numSamples) noexcept
{
    if(channels==nullptr||numChannels<=0||numSamples<=0) return;
    const int count=std::min({numChannels,channelLimit,2});
    for(int n=0;n<numSamples;++n)
    {
        if(remaining>0){speed+=speedStep;depth+=depthStep;control+=controlStep;if(--remaining==0){speed=targetSpeed;depth=targetDepth;control=targetControl;}}
        if (effectBlendRemaining > 0)
        {
            effectBlend += effectBlendStep;
            if (--effectBlendRemaining == 0)
            {
                effectBlend = effectBlendTarget;
                if (restartBlendAfterFade)
                {
                    restartBlendAfterFade = false;
                    effectBlendTarget = 1.0f;
                    effectBlendRemaining = rampSamples;
                    effectBlendStep = (effectBlendTarget - effectBlend)
                        / static_cast<float>(effectBlendRemaining);
                }
            }
        }
        const double lfo=std::sin(phase);
        const double tri=(2.0/pi)*std::asin(std::sin(phase));
        const float wave=static_cast<float>(lfo*(1.0-control)+tri*control);
        const float alpha=static_cast<float>(1.0-std::exp(-twoPi*std::clamp(250.0+control*6500.0,100.0,10000.0)/sampleRateHz));
        const float envAttack=static_cast<float>(1.0-std::exp(-1.0/(0.010*sampleRateHz)));
        const float envRelease=static_cast<float>(1.0-std::exp(-1.0/(0.150*sampleRateHz)));
        for(int ch=0;ch<count;++ch)
        {
            if(channels[ch]==nullptr) continue;
            const float dry=finiteClamp(channels[ch][n],-limit,limit,0.0f);
            const double stPhase=phase+(ch==1?0.35*pi:0.0);
            const float stLfo=static_cast<float>(std::sin(stPhase));
            float wet=dry;
            switch(current.mode)
            {
                case Mode::vibra:
                {
                    const double ms=2.0+10.0*(0.5+0.5*stLfo)*depth;
                    wet=readDelay(ch,ms*sampleRateHz*0.001); writeDelay(ch,dry); break;
                }
                case Mode::phaser:
                case Mode::liquid:
                {
                    const float sweep=0.5f+0.5f*stLfo;
                    float x=dry+(current.mode==Mode::liquid?previousWet[ch]*control*0.35f:0.0f);
                    for(int k=0;k<6;++k){const float coeff=0.08f+0.82f*sweep*depth*(current.mode==Mode::liquid?0.7f+0.3f*control:1.0f);auto& z=allpass[ch][static_cast<std::size_t>(k)];const float y=-coeff*x+z;z=x+coeff*y;x=y;}
                    wet=x; break;
                }
                case Mode::tremolo:
                    wet=dry*(1.0f-depth*(0.5f+0.5f*wave)*0.95f); break;
                case Mode::flanger:
                {
                    const double ms=0.5+9.5*(0.5+0.5*stLfo)*depth;
                    wet=readDelay(ch,ms*sampleRateHz*0.001);
                    lowpass[ch]+=alpha*(wet-lowpass[ch]); wet=lowpass[ch];
                    writeDelay(ch,dry+wet*(control*0.85f)); break;
                }
                case Mode::chorus:
                {
                    const double ms=5.0+25.0*(0.5+0.5*stLfo)*depth;
                    wet=readDelay(ch,ms*sampleRateHz*0.001);
                    writeDelay(ch,dry); break;
                }
                case Mode::rotary:
                {
                    const float slow=0.5f+0.5f*stLfo;
                    const float fast=0.5f+0.5f*static_cast<float>(std::sin(rotaryPhase*2.7+ch*0.8));
                    const float rotor=0.55f*slow+0.45f*fast;
                    wet=dry*(0.72f+0.28f*rotor*depth);
                    const double ms=4.0+5.0*rotor*depth;
                    wet=0.65f*wet+0.35f*readDelay(ch,ms*sampleRateHz*0.001);
                    writeDelay(ch,dry); break;
                }
                case Mode::autoWah:
                {
                    const float magnitude=std::abs(dry);
                    const float coeff=magnitude>envelope[ch]?envAttack:envRelease;
                    envelope[ch]+=coeff*(magnitude-envelope[ch]);
                    const float cutoff=std::clamp(300.0f+envelope[ch]*control*11000.0f+depth*1200.0f,250.0f,7000.0f);
                    const float a=static_cast<float>(1.0-std::exp(-twoPi*cutoff/sampleRateHz));
                    lowpass[ch]+=a*(dry-lowpass[ch]);
                    const float high=dry-lowpass[ch];
                    wet=(dry-lowpass[ch])* (0.5f+control*1.5f) + lowpass[ch]*0.15f;
                    wet=std::clamp(wet,-limit,limit); (void)high; break;
                }
                case Mode::stutter:
                {
                    const double hz=std::clamp(static_cast<double>(speed),0.5,20.0);
                    const double period=sampleRateHz/hz;
                    const double position=std::fmod(static_cast<double>(sampleCounter),period);
                    const double duty=0.15+0.8*control;
                    wet=position<period*duty?dry:0.0f; break;
                }
                case Mode::ring:
                {
                    const double carrier=50.0+950.0*control;
                    const float osc=static_cast<float>(std::sin(twoPi*carrier*static_cast<double>(sampleCounter)/sampleRateHz+phase));
                    wet=dry*((1.0f-depth)+depth*osc); break;
                }
                case Mode::lowBit:
                {
                    const float bits=2.0f+14.0f*control;
                    const float levels=std::pow(2.0f,bits-1.0f);
                    const float quant=std::round(dry*levels)/levels;
                    wet=heldSample[ch]*depth+quant*(1.0f-depth);
                    const int hold=std::max(1,static_cast<int>(sampleRateHz/(1000.0+19000.0*speed/20.0)));
                    if(sampleCounter%static_cast<std::uint64_t>(hold)==0u) heldSample[ch]=quant;
                    break;
                }
            }
            previousWet[ch]=std::isfinite(wet)?std::clamp(wet,-limit,limit):0.0f;
            const float routed = current.routing == Routing::serial
                ? wet : (dry + wet) * 0.5f;
            const float out = dry + (routed - dry) * effectBlend;
            channels[ch][n] = finiteClamp(out, -limit, limit, dry);
        }
        if(!delay[0].empty()){if(++writeIndex>=static_cast<int>(delay[0].size()))writeIndex=0;}
        phase+=twoPi*static_cast<double>(speed)/sampleRateHz;
        rotaryPhase+=twoPi*(0.25+static_cast<double>(speed)*0.7)/sampleRateHz;
        if(phase>=twoPi)phase=std::fmod(phase,twoPi);
        if(rotaryPhase>=twoPi)rotaryPhase=std::fmod(rotaryPhase,twoPi);
        ++sampleCounter;
    }
    for(int ch=count;ch<numChannels;++ch) if(channels[ch]!=nullptr) std::fill_n(channels[ch],numSamples,0.0f);
}
} // namespace ufx

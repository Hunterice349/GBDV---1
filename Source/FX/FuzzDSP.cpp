#include "FuzzDSP.h"
#include <algorithm>
#include <cmath>
namespace ufx { namespace {
constexpr float maxDrive=48.0f, minLevel=-24.0f,maxLevel=12.0f;
constexpr double twoPi=6.28318530717958647692;
float clampFinite(float v,float lo,float hi,float fallback) noexcept {return std::isfinite(v)?std::clamp(v,lo,hi):fallback;}
float finiteOrZero(float v) noexcept {return std::isfinite(v)?v:0.0f;}
float hp(float x,float x1,float y1,float a) noexcept {return x-x1+a*y1;}
float transistor(float x,float gain,float bias,float pos,float neg) noexcept {
 const float v=std::clamp(x*gain,-8.0f,8.0f);
 return 0.5f*(std::tanh((v+bias)*pos)+std::tanh((v+bias)*neg))
      -0.5f*(std::tanh(bias*pos)+std::tanh(bias*neg));
}
}
void FuzzDSP::SmoothedValue::reset(float v) noexcept {current=target=v;step=0;samplesRemaining=0;}
void FuzzDSP::SmoothedValue::setTarget(float v,int n) noexcept {
 if(std::abs(v-target)<1.0e-6f)return;target=v;samplesRemaining=std::max(1,n);step=(target-current)/static_cast<float>(samplesRemaining);
}
float FuzzDSP::SmoothedValue::next() noexcept {if(samplesRemaining>0){current+=step;if(--samplesRemaining==0)current=target;}return current;}
float FuzzDSP::decibelsToGain(float db) noexcept {return std::pow(10.0f,db*0.05f);}
void FuzzDSP::prepare(double sr,int channels) noexcept {
 currentSampleRate=std::isfinite(sr)&&sr>=8000.0?std::min(sr,384000.0):44100.0;
 channelLimit=std::clamp(channels,1,2);rampLength=std::max(1,static_cast<int>(std::round(currentSampleRate*.02)));
 inputHighPassCoefficient=static_cast<float>(std::exp(-twoPi*22.0/currentSampleRate));
 interstageHighPassCoefficient=static_cast<float>(std::exp(-twoPi*32.0/currentSampleRate));
 dcBlockCoefficient=static_cast<float>(std::exp(-twoPi*10.0/currentSampleRate));
 driveGain.reset(.5f);const double cutoff=500.0*std::pow(24.0,.55);
 toneCoefficient.reset(static_cast<float>(std::clamp(1.0-std::exp(-twoPi*cutoff/currentSampleRate),0.0,1.0)));
 outputGain.reset(1.0f);wetMix.reset(0.0f);reset();
}
void FuzzDSP::reset() noexcept {for(int c=0;c<2;++c){
 previousInput[c]=inputHighPassState[c]=previousStageOne[c]=interstageHighPassState[c]=0;
 toneState[c]=previousToneInput[c]=previousHighPassOutput[c]=0;}}
void FuzzDSP::setParameters(const Parameters& p) noexcept {
 const float drive=clampFinite(p.driveDb,0.0f,maxDrive,24.0f);
 const float tone=clampFinite(p.tone,0.0f,1.0f,.55f);
 const float level=clampFinite(p.levelDb,minLevel,maxLevel,0.0f);
 const float mix=clampFinite(p.mix,0.0f,1.0f,1.0f);
 driveGain.setTarget(drive/maxDrive,rampLength);
 const double cutoff=std::min(500.0*std::pow(24.0,static_cast<double>(tone)),currentSampleRate*.45);
 toneCoefficient.setTarget(static_cast<float>(std::clamp(1.0-std::exp(-twoPi*cutoff/currentSampleRate),0.0,1.0)),rampLength);
 outputGain.setTarget(decibelsToGain(level),rampLength);wetMix.setTarget(p.enabled?mix:0.0f,rampLength);
}
void FuzzDSP::processBlock(float* const* channels,int numChannels,int numSamples) noexcept {
 if(channels==nullptr||numChannels<=0||numSamples<=0)return;
 const int count=std::min(numChannels,channelLimit);
 for(int s=0;s<numSamples;++s){
  const float fuzz=driveGain.next(),toneAlpha=toneCoefficient.next(),level=outputGain.next(),mix=wetMix.next();
  const float g1=1.6f+4.8f*fuzz,g2=2.2f+12.0f*fuzz;
  const float b1=.025f+.035f*fuzz,b2=-.035f+.055f*fuzz;
  for(int c=0;c<count;++c){if(channels[c]==nullptr)continue;
   const float dry=finiteOrZero(channels[c][s]);
   const float input=hp(dry,previousInput[c],inputHighPassState[c],inputHighPassCoefficient);
   previousInput[c]=dry;inputHighPassState[c]=finiteOrZero(input);
   const float stage1=transistor(inputHighPassState[c],g1,b1,1.35f,1.08f);
   const float inter=hp(stage1,previousStageOne[c],interstageHighPassState[c],interstageHighPassCoefficient);
   previousStageOne[c]=stage1;interstageHighPassState[c]=finiteOrZero(inter);
   const float stage2=transistor(interstageHighPassState[c],g2,b2,1.48f,1.16f);
   toneState[c]+=toneAlpha*(stage2-toneState[c]);
   const float high=hp(toneState[c],previousToneInput[c],previousHighPassOutput[c],dcBlockCoefficient);
   previousToneInput[c]=toneState[c];previousHighPassOutput[c]=finiteOrZero(high);
   const float wet=previousHighPassOutput[c]*level*1.20f;
   const float out=dry+(wet-dry)*mix;
   channels[c][s]=std::isfinite(out)?std::clamp(out,-16.0f,16.0f):0.0f;
  }}
 for(int c=count;c<numChannels;++c)if(channels[c]!=nullptr)std::fill_n(channels[c],numSamples,0.0f);
}
} // namespace ufx

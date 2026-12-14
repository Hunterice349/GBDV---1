#include "EmpressDriveDSP.h"
#include <algorithm>
#include <cmath>
namespace empress_proto {
namespace { constexpr float pi=3.14159265358979323846f; }
void EmpressDriveDSP::Smooth::reset(float v) noexcept { current=target=v; increment=0.0f; remaining=0; }
void EmpressDriveDSP::Smooth::set(float v,int n) noexcept {
 if(!std::isfinite(v)) v=0.0f; if(std::abs(v-target)<1.0e-7f) return;
 target=v; remaining=std::max(1,n); increment=(target-current)/static_cast<float>(remaining);
}
float EmpressDriveDSP::Smooth::next() noexcept {
 if(remaining>0){current+=increment;if(--remaining==0)current=target;} return current;
}
float EmpressDriveDSP::clampFinite(float v,float lo,float hi,float fallback) noexcept {
 return std::isfinite(v)?std::clamp(v,lo,hi):fallback;
}
float EmpressDriveDSP::dbToGain(float db) noexcept { return std::pow(10.0f,db*0.05f); }
float EmpressDriveDSP::onePoleAlpha(float hz,double sampleRate) noexcept {
 const double f=std::clamp(static_cast<double>(hz),5.0,sampleRate*0.45);
 return static_cast<float>(1.0-std::exp(-2.0*static_cast<double>(pi)*f/sampleRate));
}
void EmpressDriveDSP::prepare(double sampleRate,int maxChannels) noexcept {
 sr=std::isfinite(sampleRate)&&sampleRate>=8000.0?std::clamp(sampleRate,8000.0,384000.0):48000.0;
 channelLimit=std::clamp(maxChannels,1,2); rampSamples=std::max(1,static_cast<int>(sr*0.02));
 gateAttackAlpha=onePoleAlpha(1000.0f,sr); reset();
 Parameters p; setParameters(p);
 drive.reset(dbToGain(p.driveDb)); midGain.reset(1.0f); bassGain.reset(1.0f); trebleGain.reset(1.0f);
 clean.reset(p.cleanBlend); wet.reset(p.mix); output.reset(1.0f); preBoost.reset(1.0f); postBoost.reset(1.0f);
 midLowAlpha.reset(onePoleAlpha(900.0f/1.41421356f,sr));
 midHighAlpha.reset(onePoleAlpha(900.0f*1.41421356f,sr));
 bassAlpha.reset(onePoleAlpha(180.0f,sr)); trebleAlpha.reset(onePoleAlpha(2500.0f,sr));
 gateThreshold.reset(0.0000316f); gateRelease.reset(onePoleAlpha(8.333f,sr));
}
void EmpressDriveDSP::reset() noexcept {
 for(int c=0;c<2;++c){midLow[c]=midHigh[c]=bassLow[c]=trebleLow[c]=0.0f;envelope[c]=0.0f;gateGain[c]=1.0f;}
}
void EmpressDriveDSP::setParameters(const Parameters& p) noexcept {
 requested=p;
 const float d=clampFinite(p.driveDb,0,40,18), mf=clampFinite(p.midFrequencyHz,200,2500,900);
 const float mg=clampFinite(p.midDb,-15,15,0), bg=clampFinite(p.bassDb,-15,15,0), tg=clampFinite(p.trebleDb,-15,15,0);
 const float cb=clampFinite(p.cleanBlend,0,1,0), mx=p.enabled?clampFinite(p.mix,0,1,1):0;
 const float out=dbToGain(clampFinite(p.outputDb,-24,12,0));
 const float boost=p.boostEnabled?dbToGain(clampFinite(p.boostDb,0,30,0)):1.0f;
 drive.set(dbToGain(d),rampSamples); midGain.set(dbToGain(mg),rampSamples);
 bassGain.set(dbToGain(bg),rampSamples); trebleGain.set(dbToGain(tg),rampSamples);
 clean.set(cb,rampSamples); wet.set(mx,rampSamples); output.set(out,rampSamples);
 preBoost.set(p.boostPre?boost:1.0f,rampSamples); postBoost.set(p.boostPre?1.0f:boost,rampSamples);
 midLowAlpha.set(onePoleAlpha(mf/1.41421356f,sr),rampSamples);
 midHighAlpha.set(onePoleAlpha(mf*1.41421356f,sr),rampSamples);
 bassAlpha.set(onePoleAlpha(180.0f,sr),rampSamples); trebleAlpha.set(onePoleAlpha(2500.0f,sr),rampSamples);
 gateThreshold.set(dbToGain(clampFinite(p.gateThresholdDb,-90,-20,-90)),rampSamples);
 const float release=clampFinite(p.gateReleaseMs,20,1000,120);
 gateRelease.set(onePoleAlpha(1000.0f/release,sr),rampSamples);
}
void EmpressDriveDSP::processBlock(float* const* channels,int numChannels,int numSamples) noexcept {
 if(!channels||numChannels<=0||numSamples<=0)return;
 const int count=std::min(numChannels,channelLimit);
 const float bias=clampFinite(requested.bias,-0.5f,0.5f,0.08f),biasOffset=std::tanh(bias);
 for(int i=0;i<numSamples;++i){
  const float g=drive.next(),mg=midGain.next(),bg=bassGain.next(),tg=trebleGain.next();
  const float cb=clean.next(),mx=wet.next(),og=output.next(),pre=preBoost.next(),post=postBoost.next();
  const float mlA=midLowAlpha.next(),mhA=midHighAlpha.next(),bA=bassAlpha.next(),tA=trebleAlpha.next();
  const float threshold=gateThreshold.next(),relA=gateRelease.next();
  for(int c=0;c<count;++c){
   if(!channels[c])continue;
   const float dry=std::isfinite(channels[c][i])?std::clamp(channels[c][i],-16.0f,16.0f):0.0f;
   const float input=dry*pre;
   midLow[c]+=mlA*(input-midLow[c]); midHigh[c]+=mhA*(input-midHigh[c]);
   const float midBand=midHigh[c]-midLow[c],preShaped=input+midBand*(mg-1.0f);
   const float driven=preShaped*g;
   // Clean-room asymmetric soft clip starting curve; not a recovered factory circuit.
   const float clipped=(std::tanh(driven+bias)-biasOffset)/std::max(0.25f,1.0f-biasOffset*biasOffset);
   const float blended=clipped+(preShaped-clipped)*cb,wetInput=blended*post;
   bassLow[c]+=bA*(wetInput-bassLow[c]); trebleLow[c]+=tA*(wetInput-trebleLow[c]);
   const float eq=wetInput+bassLow[c]*(bg-1.0f)+(wetInput-trebleLow[c])*(tg-1.0f);
   const float magnitude=std::abs(dry),envA=magnitude>envelope[c]?gateAttackAlpha:relA;
   envelope[c]+=envA*(magnitude-envelope[c]);
   const float gateTarget=threshold<=0.000032f||envelope[c]>=threshold?1.0f:0.02f;
   const float gateA=gateTarget>gateGain[c]?gateAttackAlpha:relA; gateGain[c]+=gateA*(gateTarget-gateGain[c]);
   const float effected=eq*gateGain[c]*og,result=dry+(effected-dry)*mx;
   channels[c][i]=std::isfinite(result)?std::clamp(result,-16.0f,16.0f):0.0f;
  }
  for(int c=count;c<numChannels;++c)if(channels[c])channels[c][i]=0.0f;
 }
}
}
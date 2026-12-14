#include "EmpressDriveDSP.h"
#include <algorithm>
#include <cmath>
namespace empress_proto {
namespace { constexpr float pi=3.14159265358979323846f; }
void EmpressDriveDSP::Smooth::reset(float v) noexcept { current=target=v; increment=0.0f; remaining=0; }
void EmpressDriveDSP::Smooth::set(float v,int n) noexcept {
 if(!std::isfinite(v)) v=0.0f;
 if(std::abs(v-target)<1.0e-7f) return;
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
float EmpressDriveDSP::timeConstantAlpha(float milliseconds,double sampleRate) noexcept {
 const double seconds=std::max(0.001,static_cast<double>(milliseconds)*0.001);
 return static_cast<float>(1.0-std::exp(-1.0/(seconds*sampleRate)));
}
float EmpressDriveDSP::clip(float x,float bias,float biasOffset) noexcept {
 return (std::tanh(x+bias)-biasOffset)/std::max(0.25f,1.0f-biasOffset*biasOffset);
}
void EmpressDriveDSP::buildOversamplingFilter() noexcept {
 // 2x interpolation/decimation low-pass, Blackman-windowed half-band FIR.
 // 65 taps give 32 high-rate samples = exactly 16 host samples of group delay.
 constexpr float cutoff=0.25f;
 float sum=0.0f;
 for(int n=0;n<firSize;++n){
  const int m=n-(firSize-1)/2;
  const float ideal=m==0?2.0f*cutoff:std::sin(2.0f*pi*cutoff*static_cast<float>(m))/(pi*static_cast<float>(m));
  const float phase=2.0f*pi*static_cast<float>(n)/static_cast<float>(firSize-1);
  const float window=0.42f-0.5f*std::cos(phase)+0.08f*std::cos(2.0f*phase);
  oversampleCoefficients[static_cast<std::size_t>(n)]=ideal*window;
  sum+=ideal*window;
 }
 if(std::abs(sum)>1.0e-12f) for(auto& c:oversampleCoefficients)c/=sum;
}
void EmpressDriveDSP::prepare(double sampleRate,int maxChannels) noexcept {
 sr=std::isfinite(sampleRate)&&sampleRate>=8000.0?std::clamp(sampleRate,8000.0,384000.0):48000.0;
 channelLimit=std::clamp(maxChannels,1,2); rampSamples=std::max(1,static_cast<int>(sr*0.02));
 buildOversamplingFilter(); reset(); gateAttackAlpha=onePoleAlpha(1000.0f,sr); gateEnvelopeReleaseAlpha=timeConstantAlpha(10.0f,sr);
 Parameters p; setParameters(p);
 drive.reset(dbToGain(p.driveDb)); midGain.reset(1.0f); bassGain.reset(1.0f); trebleGain.reset(1.0f);
 clean.reset(p.cleanBlend); wet.reset(p.mix); output.reset(1.0f); preBoost.reset(1.0f); postBoost.reset(1.0f);
 midLowAlpha.reset(onePoleAlpha(900.0f/1.41421356f,sr));
 midHighAlpha.reset(onePoleAlpha(900.0f*1.41421356f,sr));
 bassAlpha.reset(onePoleAlpha(180.0f,sr)); trebleAlpha.reset(onePoleAlpha(2500.0f,sr));
 gateThreshold.reset(dbToGain(-90.0f)); gateRelease.reset(timeConstantAlpha(120.0f,sr));
}
void EmpressDriveDSP::reset() noexcept {
 for(int c=0;c<2;++c){
  midLow[c]=midHigh[c]=bassLow[c]=trebleLow[c]=0.0f;
  envelope[c]=0.0f;gateGain[c]=1.0f;previousDriven[c]=0.0f;
  oversampleHistory[c].fill(0.0f);dryDelay[c].fill(0.0f);cleanDelay[c].fill(0.0f);firWrite[c]=0;
 }
 delayWrite=0;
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
 gateRelease.set(timeConstantAlpha(release,sr),rampSamples);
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
   // Two-times oversampling: interpolate, waveshape at 2x, then low-pass decimate.
   float filteredClip=0.0f;
   for(int phase=0;phase<oversampling;++phase){
    const float t=static_cast<float>(phase+1)/static_cast<float>(oversampling);
    const float highRateInput=previousDriven[c]+(driven-previousDriven[c])*t;
    const float shaped=clip(highRateInput,bias,biasOffset);
    const int write=firWrite[c];
    oversampleHistory[c][static_cast<std::size_t>(write)]=shaped;
    float acc=0.0f; int read=write;
    for(int k=0;k<firSize;++k){
     acc+=oversampleCoefficients[static_cast<std::size_t>(k)]*oversampleHistory[c][static_cast<std::size_t>(read)];
     if(--read<0)read=firSize-1;
    }
    firWrite[c]=(write+1)%firSize;
    if(phase==oversampling-1)filteredClip=acc;
   }
   previousDriven[c]=driven;
   // Align clean blend and host dry paths to the oversampling FIR's 16-sample host delay.
   const float delayedClean=cleanDelay[c][static_cast<std::size_t>(delayWrite)];
   cleanDelay[c][static_cast<std::size_t>(delayWrite)]=preShaped;
   const float delayedDry=dryDelay[c][static_cast<std::size_t>(delayWrite)];
   dryDelay[c][static_cast<std::size_t>(delayWrite)]=dry;
   const float blended=filteredClip+(delayedClean-filteredClip)*cb,wetInput=blended*post;
   bassLow[c]+=bA*(wetInput-bassLow[c]); trebleLow[c]+=tA*(wetInput-trebleLow[c]);
   const float eq=wetInput+bassLow[c]*(bg-1.0f)+(wetInput-trebleLow[c])*(tg-1.0f);
   const float magnitude=std::abs(dry),envA=magnitude>envelope[c]?gateAttackAlpha:gateEnvelopeReleaseAlpha;
   envelope[c]+=envA*(magnitude-envelope[c]);
   const float gateTarget=threshold<=0.000032f||envelope[c]>=threshold?1.0f:0.02f;
   const float gateA=gateTarget>gateGain[c]?gateAttackAlpha:relA; gateGain[c]+=gateA*(gateTarget-gateGain[c]);
   const float effected=eq*gateGain[c]*og,result=delayedDry+(effected-delayedDry)*mx;
   channels[c][i]=std::isfinite(result)?std::clamp(result,-16.0f,16.0f):0.0f;
  }
  delayWrite=(delayWrite+1)%latency;
  for(int c=count;c<numChannels;++c)if(channels[c])channels[c][i]=0.0f;
 }
}
}
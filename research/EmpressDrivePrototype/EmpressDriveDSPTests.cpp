#include "EmpressDriveDSP.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>
namespace {
void check(bool ok,const char* m){if(!ok){std::cerr<<"FAIL: "<<m<<'\n';std::exit(1);}}
std::vector<float> sine(int n,float hz,float amp=0.25f,float sr=48000.0f){
 std::vector<float>x(static_cast<std::size_t>(n));for(int i=0;i<n;++i)x[static_cast<std::size_t>(i)]=amp*std::sin(6.28318530718f*hz*i/sr);return x;
}
double diff(const std::vector<float>&a,const std::vector<float>&b){double d=0;for(std::size_t i=1024;i<a.size();++i)d+=std::abs(double(a[i]-b[i]));return d;}
void finite(const std::vector<float>&x){for(float v:x)check(std::isfinite(v),"output must be finite");}
double amplitudeAt(const std::vector<float>&x,double hz,double sr){
 double re=0.0,im=0.0; const std::size_t start=2048;
 for(std::size_t i=start;i<x.size();++i){const double a=6.283185307179586*hz*static_cast<double>(i)/sr;re+=x[i]*std::cos(a);im-=x[i]*std::sin(a);}
 return 2.0*std::sqrt(re*re+im*im)/static_cast<double>(x.size()-start);
}
}
int main(){
 constexpr int n=8192;
 {auto x=sine(n,220),original=x;empress_proto::EmpressDriveDSP d;d.prepare(48000,1);empress_proto::EmpressDriveDSP::Parameters p;p.mix=0;d.setParameters(p);float*c[]={x.data()};d.processBlock(c,1,n);check(d.latencySamples()==16,"oversampling latency must be reported");for(int i=2048;i<n;++i)check(std::abs(x[i]-original[i-16])<1e-6f,"MIX=0 must be dry and latency aligned");}
 {auto a=sine(n,110),b=a;empress_proto::EmpressDriveDSP da,db;da.prepare(48000,1);db.prepare(48000,1);empress_proto::EmpressDriveDSP::Parameters p,q;p.driveDb=3;q.driveDb=38;da.setParameters(p);db.setParameters(q);float*ca[]={a.data()};float*cb[]={b.data()};da.processBlock(ca,1,n);db.processBlock(cb,1,n);check(diff(a,b)>2.0,"Drive must change transfer response");}
 {auto a=sine(n,700),b=a;empress_proto::EmpressDriveDSP da,db;da.prepare(48000,1);db.prepare(48000,1);empress_proto::EmpressDriveDSP::Parameters p,q;p.driveDb=q.driveDb=18;p.midDb=-12;p.midFrequencyHz=250;q.midDb=12;q.midFrequencyHz=2200;da.setParameters(p);db.setParameters(q);float*ca[]={a.data()};float*cb[]={b.data()};da.processBlock(ca,1,n);db.processBlock(cb,1,n);check(diff(a,b)>1.0,"Mid EQ must respond to frequency and gain");}
 {auto l=sine(n,110);std::vector<float>r(static_cast<std::size_t>(n),0);empress_proto::EmpressDriveDSP d;d.prepare(48000,2);empress_proto::EmpressDriveDSP::Parameters p;p.driveDb=35;d.setParameters(p);float*c[]={l.data(),r.data()};d.processBlock(c,2,n);for(float v:r)check(std::abs(v)<1e-8f,"No cross-channel leakage");}
 {empress_proto::EmpressDriveDSP d;d.prepare(192000,2);empress_proto::EmpressDriveDSP::Parameters p;p.driveDb=std::numeric_limits<float>::quiet_NaN();p.midFrequencyHz=std::numeric_limits<float>::infinity();p.outputDb=1000;p.bias=100;d.setParameters(p);std::vector<float>l={NAN,INFINITY,-INFINITY,1e30f,-1e30f},r=l;float*c[]={l.data(),r.data()};d.processBlock(c,2,5);finite(l);finite(r);}
 for(double sr:{44100.0,48000.0,88200.0,96000.0,192000.0}){auto x=sine(4096,440,0.8f,float(sr));empress_proto::EmpressDriveDSP d;d.prepare(sr,1);empress_proto::EmpressDriveDSP::Parameters p;p.driveDb=40;p.boostEnabled=true;p.boostDb=30;p.boostPre=true;p.gateThresholdDb=-55;d.setParameters(p);float*c[]={x.data()};d.processBlock(c,1,4096);finite(x);}
 { // Verify suppression of folded 7th-harmonic energy at 1 kHz.
  constexpr int count=48000;auto x=sine(count,7000.0f,0.8f),reference=x;
  empress_proto::EmpressDriveDSP d;d.prepare(48000,1);empress_proto::EmpressDriveDSP::Parameters p;p.driveDb=40;p.mix=1;p.gateThresholdDb=-90;d.setParameters(p);float*c[]={x.data()};d.processBlock(c,1,count);
  const float gain=std::pow(10.0f,2.0f);for(std::size_t i=0;i<reference.size();++i)reference[i]=std::tanh(reference[i]*gain+0.08f)-std::tanh(0.08f);
  const double aliasOversampled=amplitudeAt(x,1000.0,48000.0),aliasNaive=amplitudeAt(reference,1000.0,48000.0);
  check(aliasOversampled<aliasNaive*0.75,"2x oversampling should reduce folded 7th-harmonic energy");
 }
 { // Multi-point 5th-harmonic alias regression: 5-11 kHz and several drive levels.
  for(double frequency:{5000.0,7000.0,9000.0,11000.0}) for(float driveDb:{12.0f,24.0f,36.0f,40.0f}) {
   constexpr int count=48000;auto x=sine(count,static_cast<float>(frequency),0.8f),reference=x;
   empress_proto::EmpressDriveDSP d;d.prepare(48000,1);
   empress_proto::EmpressDriveDSP::Parameters p;p.driveDb=driveDb;p.mix=1;p.gateThresholdDb=-90;d.setParameters(p);
   float*c[]={x.data()};d.processBlock(c,1,count);
   const float gain=std::pow(10.0f,driveDb/20.0f);
   for(auto&v:reference)v=std::tanh(v*gain+0.08f)-std::tanh(0.08f);
   double alias=std::fmod(5.0*frequency,48000.0);if(alias>24000.0)alias=48000.0-alias;
   const double a=amplitudeAt(x,alias,48000.0),b=amplitudeAt(reference,alias,48000.0);
   check(a<b*0.75,"oversampling must reduce 5th-harmonic foldback across the sweep");
  }
 }
 { // Block-by-block automation must remain finite and avoid hard parameter-step discontinuities.
  constexpr int block=64,blocks=160;std::vector<float>x(static_cast<std::size_t>(block));
  empress_proto::EmpressDriveDSP d;d.prepare(48000,1);
  empress_proto::EmpressDriveDSP::Parameters stable;stable.driveDb=18;stable.gateThresholdDb=-90;d.setParameters(stable);
  float*c[]={x.data()};
  for(int warm=0;warm<8;++warm){for(int i=0;i<block;++i)x[static_cast<std::size_t>(i)]=0.08f;d.processBlock(c,1,block);}
  float previous=x.back(),maxStep=0.0f;
  for(int b=0;b<blocks;++b){
   empress_proto::EmpressDriveDSP::Parameters p;p.driveDb=(b%2)?36.0f:6.0f;p.midDb=(b%2)?10.0f:-10.0f;p.mix=1.0f;p.gateThresholdDb=-90;
   d.setParameters(p);
   for(int i=0;i<block;++i)x[static_cast<std::size_t>(i)]=0.08f;
   d.processBlock(c,1,block);
   for(float v:x){check(std::isfinite(v),"automated output must remain finite");maxStep=std::max(maxStep,std::abs(v-previous));previous=v;}
  }
  std::cout<<"automation_max_sample_step="<<maxStep<<"\n";
  check(maxStep<0.08f,"parameter automation must not create a hard step larger than the test limit");
 }
 {empress_proto::EmpressDriveDSP d;d.prepare(48000,1);d.processBlock(nullptr,1,0);float*none[]={nullptr};d.processBlock(none,1,32);}
 std::cout<<"EmpressDriveDSP prototype tests passed.\n";
}
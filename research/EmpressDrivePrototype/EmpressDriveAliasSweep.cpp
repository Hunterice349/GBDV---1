#include "EmpressDriveDSP.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {
constexpr double pi=3.14159265358979323846;
constexpr int sampleRate=48000, sampleCount=48000, analysisStart=8000;
std::vector<float> makeTone(double frequency,float amplitude){
 std::vector<float> x(sampleCount);
 for(int i=0;i<sampleCount;++i)x[static_cast<std::size_t>(i)]=amplitude*static_cast<float>(std::sin(2.0*pi*frequency*i/sampleRate));
 return x;
}
double toneAmplitude(const std::vector<float>& x,double frequency){
 double re=0.0,im=0.0;
 for(int i=analysisStart;i<sampleCount;++i){
  const double phase=2.0*pi*frequency*i/sampleRate;
  re+=x[static_cast<std::size_t>(i)]*std::cos(phase);
  im-=x[static_cast<std::size_t>(i)]*std::sin(phase);
 }
 return 2.0*std::hypot(re,im)/(sampleCount-analysisStart);
}
double foldedFrequency(int harmonic,double input){
 double f=std::fmod(harmonic*input,sampleRate);
 if(f>sampleRate*0.5)f=sampleRate-f;
 return f;
}
}
int main(){
 std::cout<<std::fixed<<std::setprecision(3);
 std::cout<<"Full-chain alias sweep: 2x linear interpolation -> asymmetric tanh -> 65-tap FIR decimator\n";
 std::cout<<"48 kHz, 0.8 peak input, steady-state window "<<(sampleCount-analysisStart)<<" samples\n";
 std::cout<<"freq_hz,drive_db,harmonic,fold_hz,naive_dbfs,oversampled_dbfs,delta_db\n";
 int cases=0; double worstDelta=0.0,meanDelta=0.0;
 for(double frequency:{700.0,1300.0,2300.0,3700.0,5300.0,7100.0,9300.0,11300.0}){
  for(float driveDb:{12.0f,20.0f,28.0f,36.0f,40.0f}){
   auto processed=makeTone(frequency,0.8f),naive=processed;
   empress_proto::EmpressDriveDSP dsp;dsp.prepare(sampleRate,1);
   empress_proto::EmpressDriveDSP::Parameters p;p.driveDb=driveDb;p.mix=1.0f;p.gateThresholdDb=-90.0f;p.bias=0.08f;
   dsp.setParameters(p);float* channels[]={processed.data()};dsp.processBlock(channels,1,sampleCount);
   const double gain=std::pow(10.0,driveDb/20.0),bias=0.08;
   const double offset=std::tanh(bias),normalizer=std::max(0.25,1.0-offset*offset);
   for(float& v:naive)v=static_cast<float>((std::tanh(v*gain+bias)-offset)/normalizer);
   for(int harmonic=2;harmonic<=12;++harmonic){
    const double alias=foldedFrequency(harmonic,frequency);
    if(alias<frequency*1.08||alias>sampleRate*0.48)continue;
    const double a=std::max(1.0e-12,toneAmplitude(naive,alias));
    const double b=std::max(1.0e-12,toneAmplitude(processed,alias));
    const double ad=20.0*std::log10(a),bd=20.0*std::log10(b),delta=bd-ad;
    std::cout<<frequency<<","<<driveDb<<","<<harmonic<<","<<alias<<","<<ad<<","<<bd<<","<<delta<<"\n";
    worstDelta=std::max(worstDelta,delta);meanDelta+=delta;++cases;
   }
  }
 }
 if(cases==0)return 2;
 meanDelta/=cases;
 std::cout<<"SUMMARY cases="<<cases<<" mean_delta_db="<<meanDelta<<" worst_delta_db="<<worstDelta<<"\n";
 // Diagnostic only: this sweep records the complete-chain behavior without
 // imposing an unvalidated universal alias-rejection threshold.
 return 0;
}

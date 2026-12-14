#include "EmpressDriveDSP.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <vector>
int main(){
 constexpr int block=256,blocks=2500;
 for(double sr:{44100.0,48000.0,96000.0,192000.0}) for(int channels:{1,2}){
  std::vector<float> left(block),right(block);
  for(int i=0;i<block;++i){left[static_cast<std::size_t>(i)]=0.2f*std::sin(6.28318530718f*440.0f*i/static_cast<float>(sr));right[static_cast<std::size_t>(i)]=0.2f*std::sin(6.28318530718f*442.0f*i/static_cast<float>(sr));}
  empress_proto::EmpressDriveDSP dsp;dsp.prepare(sr,channels);
  empress_proto::EmpressDriveDSP::Parameters p;p.driveDb=32;p.midDb=4;p.trebleDb=2;p.boostEnabled=true;p.boostDb=6;dsp.setParameters(p);
  float* ptrs[]={left.data(),right.data()};
  const auto start=std::chrono::steady_clock::now();
  for(int n=0;n<blocks;++n)dsp.processBlock(ptrs,channels,block);
  const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
  const double audioSeconds=static_cast<double>(blocks*block)/sr;
  const double realtimePercent=100.0*elapsed/audioSeconds;
  std::cout<<"sr="<<static_cast<int>(sr)<<" channels="<<channels<<" block="<<block
           <<" realtime_cpu_percent="<<realtimePercent<<"\n";
  if(!std::isfinite(realtimePercent)||realtimePercent<=0.0)return 1;
 }
}
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <iomanip>
#include <iostream>
#include <limits>
namespace {
constexpr int taps=65;
constexpr double pi=3.1415926535897932384626433832795, fs=96000.0;
using Complex=std::complex<double>;
std::array<double,taps> makeCoefficients(){
 std::array<double,taps> h{}; double sum=0.0;
 for(int n=0;n<taps;++n){
  const int m=n-(taps-1)/2;
  const double ideal=m==0?0.5:std::sin(0.5*pi*static_cast<double>(m))/(pi*static_cast<double>(m));
  const double phase=2.0*pi*static_cast<double>(n)/static_cast<double>(taps-1);
  const double window=0.42-0.5*std::cos(phase)+0.08*std::cos(2.0*phase);
  h[static_cast<std::size_t>(n)]=ideal*window; sum+=h[static_cast<std::size_t>(n)];
 }
 for(auto& v:h){v/=sum;}
 return h;
}
Complex response(const std::array<double,taps>& h,double hz){
 Complex value{};
 for(int n=0;n<taps;++n){
  const double a=-2.0*pi*hz*static_cast<double>(n)/fs;
  value+=h[static_cast<std::size_t>(n)]*Complex(std::cos(a),std::sin(a));
 }
 return value;
}
double db(double x){return 20.0*std::log10(std::max(x,1.0e-15));}
}
int main(){
 const auto h=makeCoefficients();
 double symmetryError=0.0;
 for(int n=0;n<taps;++n)symmetryError=std::max(symmetryError,std::abs(h[static_cast<std::size_t>(n)]-h[static_cast<std::size_t>(taps-1-n)]));
 double passMin=std::numeric_limits<double>::infinity(),passMax=-passMin,stopMax=-passMin,worstStopHz=0.0;
 for(int hz=0;hz<=48000;hz+=10){
  const double level=db(std::abs(response(h,static_cast<double>(hz))));
  if(hz<=20000){passMin=std::min(passMin,level);passMax=std::max(passMax,level);}
  if(hz>=26000&&level>stopMax){stopMax=level;worstStopHz=static_cast<double>(hz);}
 }
 constexpr double delta=1.0; double worstDelayError=0.0;
 for(double hz=100.0;hz<=20000.0;hz+=100.0){
  const Complex lo=response(h,hz-delta),hi=response(h,hz+delta);
  const double measured=-std::arg(hi*std::conj(lo))/(4.0*pi*delta/fs);
  worstDelayError=std::max(worstDelayError,std::abs(measured-32.0));
 }
 std::cout<<std::fixed<<std::setprecision(6);
 std::cout<<"FIR analysis: 65-tap Blackman-windowed low-pass, high-rate Fs=96000 Hz\n";
 std::cout<<"DC gain: "<<std::abs(response(h,0.0))<<"\n";
 std::cout<<"Symmetry max error: "<<symmetryError<<"\n";
 std::cout<<"Passband (0-20000 Hz) min/max: "<<passMin<<" / "<<passMax<<" dB\n";
 std::cout<<"Passband peak-to-peak ripple: "<<passMax-passMin<<" dB\n";
 std::cout<<"Stopband (26000-48000 Hz) worst: "<<stopMax<<" dB at "<<worstStopHz<<" Hz\n";
 std::cout<<"Theoretical group delay: 32 high-rate samples = 16 host samples\n";
 std::cout<<"Numerical group-delay max error (100-20000 Hz): "<<worstDelayError<<" high-rate samples\n";
 std::cout<<"Point response:\n";
 for(double hz:{5000.0,10000.0,15000.0,18000.0,20000.0,22000.0,24000.0,26000.0,28000.0,30000.0,36000.0,40000.0,44000.0})
  std::cout<<"  "<<std::setw(8)<<hz<<" Hz: "<<std::setw(11)<<db(std::abs(response(h,hz)))<<" dB\n";
 const bool ok=std::abs(std::abs(response(h,0.0))-1.0)<1.0e-9&&symmetryError<1.0e-12&&(passMax-passMin)<0.02&&stopMax<-20.0&&worstDelayError<0.01;
 std::cout<<"FIR analysis checks: "<<(ok?"PASS":"FAIL")<<"\n"; return ok?0:1;
}

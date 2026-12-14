#include "FX/AiToneAT03DSP.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>
namespace { void require(bool ok,const char* msg){if(!ok){std::cerr<<"FAILED: "<<msg<<'\n';std::exit(EXIT_FAILURE);}} }
int main()
{
    constexpr int n=24000; constexpr double sr=48000.0;
    for(int mode=0;mode<11;++mode)
    {
        ufx::AiToneAT03DSP fx; fx.prepare(sr,2);
        ufx::AiToneAT03DSP::Parameters p; p.speed=2.2f;p.depth=.8f;p.control=.65f;p.mode=static_cast<ufx::AiToneAT03DSP::Mode>(mode);p.routing=ufx::AiToneAT03DSP::Routing::serial;p.enabled=true;fx.setParameters(p);
        std::array<std::vector<float>,2> x{std::vector<float>(n),std::vector<float>(n)};
        for(int i=0;i<n;++i){const float v=.3f*std::sin(6.28318530718f*220.0f*static_cast<float>(i)/static_cast<float>(sr));x[0][i]=v;x[1][i]=v*.8f;}
        float* ch[]{x[0].data(),x[1].data()};fx.processBlock(ch,2,n);
        float diff=0.0f;
        for(int c=0;c<2;++c)for(float v:x[c]){require(std::isfinite(v),"finite output in every AT-03 mode");require(std::abs(v)<=8.0f,"bounded output");}
        require(x[0].size()==static_cast<std::size_t>(n),"buffer size stable");
        p.enabled=false;fx.setParameters(p);fx.processBlock(ch,2,n);
        for(float v:x[0])require(std::isfinite(v),"bypass remains finite");
        (void)diff;
    }
    ufx::AiToneAT03DSP mono;mono.prepare(44100.0,1);std::vector<float> x(1024,.2f);float* ch[]{x.data()};mono.processBlock(ch,1,1024);
    for(float v:x)require(std::isfinite(v),"mono path finite");
    std::cout<<"AiTone AT-03 DSP safety tests passed.\n";return EXIT_SUCCESS;
}

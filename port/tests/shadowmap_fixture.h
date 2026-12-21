#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <array>
#include <string>

namespace shadowmap {
using U=unsigned;
using gpg::Vector4;
using gpg::Matrix4;
using floats::Print;
struct Sample {
    unsigned fidelity,bits;
    bool empty;
    Matrix4 camera,receiver,ortho,compare;
    explicit Sample(unsigned i) : fidelity(1+(i/16)%4),bits(i%16),empty(bool((i/13)&1)) {
        floats::Random rng{0xac3983u+37*i};
        float x=1+float(rng.Next()%255)/128.f;
        camera={{{x,0,0,0},{0,x*2,0,0},{0,0,-1.03f,-1},{0,0,-.125f,0}}};
        for (auto* m:{&receiver,&ortho,&compare})
            for (auto& row:m->row) for (auto& k:row) k=rng.Value();
    }
};
inline void Target(unsigned w,unsigned h,unsigned format,bool texture) {
    std::printf("T%ux%u/%u/%d ",w,h,format,texture);
}
inline void Quality(unsigned size,float low,float high,float bias,float slope) {
    Print(size);
    if (size>4) { Print(low); Print(high); Print(bias); Print(slope); }
}
inline void Constant(const char* key,const char* value) { std::printf("%s=%s ",key,value); }
inline void Clear(bool c,bool d,bool s,U rgba,float z,U mask) {
    std::printf("clear%d%d%d ",c,d,s);
    Print(rgba);Print(z);Print(mask);
}
inline void Viewport(U x,U y,U w,U h,float lo,float hi) {
    std::printf("view%u,%u/%ux%u ",x,y,w,h);Print(lo);Print(hi);
}
template<class Host> int Exercise(unsigned count) {
    for (U i=0;i<count;++i) {
        Sample sample(i);
        Host host;
        std::printf("%u ",i);
        host.Draw(sample,sample.fidelity,sample.empty);
        host.Draw(sample,0,true);
        host.Draw(sample,sample.fidelity%4+1,false);
        std::puts("");
    }
    return 0;
}
} // namespace shadowmap

#pragma once
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <initializer_list>

namespace physbody {
using U=std::uint32_t;
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
inline void Dump(const void* p,U n) {
    for (auto* q=static_cast<const char*>(p);n;--n,q+=4) {
        U v;
        std::memcpy(&v,q,4);std::printf(" %x",v);
    }
}
struct Trial {
    float params[10],pose[7],angular[3],velocity[3],previous[3],scale,span;
    bool valid,motion,body,air,jump;
    Trial(U i) {
        U seed=0x813bu+i*13675u;
        auto next=[&](){seed=seed*1103515245u+12345;return seed>>9;};
        auto val=[&](){return float(int(next()%401)-200)*.03125f;};
        for (float& v:params) v=val();
        for (U j:{0u,4u,5u,6u}) params[j]=float(1+next()%32)*.3125f;
        for (float& v:pose) v=val();
        for (int k=0;k<4;++k) pose[k]*=.125f;
        if (i%8==2) {pose[0]=1;pose[1]=pose[2]=pose[3]=0;}
        for (float& v:angular) v=val();
        for (float& v:velocity) v=val();
        for (float& v:previous) v=val();
        scale=val();span=i%3==2 ? 1:val()*.5f;
        valid=i%19!=0;motion=i%13!=0;body=i%11!=0;
        air=next()%3!=1;jump=next()%5==2;
    }
};
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for(U i=0;i<n;++i) {
        Trial t(i);std::printf("%u",i);
        T{}(t);
        std::puts("");
    }
    return 0;
}
} // namespace physbody

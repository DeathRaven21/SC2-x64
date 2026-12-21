#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <limits>

namespace impulse {
using Vec=gpg::Vector3;
using U=std::uint32_t;
using floats::Bits;
constexpr char script[]=R"(
result=''
local function event(self,name,last) result=result..name..'/'..last..';' end
actor={OnLayerChange=event, OnMotionStateChange=event}
)";
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"Unit impulse assertion at %d\n",line); std::abort(); }
}
inline void Print(const void* ptr,unsigned n) {
    for (unsigned i=0;i<n;++i) {
        U word;
        std::memcpy(&word,static_cast<const char*>(ptr)+4*i,4);
        std::printf("%08x",word);
    }
}
struct Trial {
    U seed,mask,layer,movement,state;
    bool dead,building,ballistic,canFly,agent;
    int status;
    Vec impulse,velocity,prior,body,spin,cumulative;
    float gravity,overrideValue,margin,params[10],pose[7];
    explicit Trial(U i) {
        floats::Random r{i*0x4d51a1u+745};
        seed=r.Next();mask=r.Next();
        movement=i%5==0 ? 2:1;
        dead=i%19==0;building=i%17==0;
        state=(mask>>8)%4;
        ballistic=mask&1;canFly=mask&2;agent=mask&4;
        layer=(mask&8 || agent) ? 16:1;
        status=int(r.Next()%9)-2;
        auto scalar=[&] { return r.Value()*.01f; };
        auto vec=[&] { return Vec{scalar(),scalar(),scalar()}; };
        velocity=vec();prior=vec();impulse=vec();body=vec();spin=vec();cumulative=vec();
        if (i%7==0) body={0,.001f,0};
        if (i%11==0) body={0,0,0};
        if (i%23==0) impulse=velocity=Vec{};
        gravity=(mask&16) ? std::numeric_limits<float>::max():scalar();
        overrideValue=scalar();margin=float(r.Next()%100);
        for (auto& x:params) x=float(r.Next()%40+1)*.05f;
        if (i%13==0) params[0]=0;
        for (auto& x:pose) x=scalar();
        switch (i%4) {
        case 0:pose[0]=.8f;pose[1]=.36f;pose[2]=.48f;pose[3]=0;break;
        case 1:pose[0]=1;pose[1]=pose[2]=pose[3]=0;break;
        case 2:pose[0]=pose[1]=.5f;pose[2]=pose[3]=-.5f;break;
        default:pose[0]=.6f;pose[1]=0;pose[2]=.8f;pose[3]=0;break;
        }
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::strtoul(argv[1],nullptr,10)):2048;
    Driver driver;
    for (U i=0;i<count;++i) driver.Run(Trial(i));
    return 0;
}
} // namespace impulse
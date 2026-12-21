#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cmath>

namespace weapongate {
using U=std::uint32_t;
using B=std::uint8_t;
using gpg::Vector3;
using floats::Print;

struct Sample {
    Vector3 location,previous,velocity,target;
    float q[4],pending[4],water,offset,elevation,speedLimit,multiplier,maxRange,minRange;
    std::uint64_t flags;
    U layer,blocked;
    bool fly,winged,unpack,locks,animation,above,below,wet,automatic,bomb,ready;
    int bone;
    Sample(U i,floats::Random& rng) {
        auto number=[&] { return (int(rng.Next()%201)-100)*.25f; };
        location={number(),number(),number()};
        velocity={number(),number(),number()};
        previous=location-velocity*.125f;
        target=location+Vector3{number(),number(),number()};
        for (int j=0;j<4;++j) { q[j]=number()*.05f;pending[j]=number()*.05f; }
        U a=rng.Next(),b=rng.Next();
        flags=(std::uint64_t((a>>7)&1)<<1)|(std::uint64_t((a>>9)&1)<<42);
        if (i%41==0) flags|=1ull<<13;
        if (i%47==0) flags|=1ull<<48;
        if (i%7==0) flags|=1ull<<53;
        blocked=i%79==0 ? 17:0;
        layer=(a&1)?16:1;
        fly=a&2;winged=a&4;unpack=a&8;animation=a&16;locks=a&32;
        above=(a&0xc0)==0;below=(a&0x300)==0;
        wet=b&1;automatic=b&2;bomb=b&4;ready=(b&0x18)!=0;
        bone=(b&0x20)?-1:3;
        water=i%3 ? number():location.y;
        offset=number();elevation=number();
        speedLimit=4*std::abs(number());multiplier=(b>>8)%8*.25f;
        maxRange=std::abs(number())*2;minRange=std::abs(number())*.5f;
        if (i%5==0) {
            flags=(1ull<<42);blocked=0;bone=-1;automatic=false;
            above=below=unpack=false;layer=16;ready=fly=winged=bomb=true;
            q[0]=1;q[1]=q[3]=0;q[2]=0;
            elevation=4;offset=(i%25==0)?2.99f:3;
            location={};target={0,0,float(i%17)};
            if (i%3==0) target.x=target.z*.57735f;
            if (i%9==0) target.z=-target.z;
            minRange=2;maxRange=13;
        }
        if (i%19==0) {
            automatic=true;bomb=unpack=above=below=false;
            blocked=0;flags=0;layer=16;ready=fly=winged=true;
            multiplier=1;speedLimit=40;
            previous=location-Vector3{0,0,i%2?1.f:.999f};
        }
    }
};

template<class T> int Cases(int argc,char** argv) {
    floats::Random rng{0x554ae207};
    int count=argc>1?std::atoi(argv[1]):8192;
    T scene;
    for (int i=0;i<count;++i) {
        scene.Test(Sample(i,rng));
        std::putchar('\n');
    }
    return 0;
}
} // namespace weapongate

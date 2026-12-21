#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace queries {
using U=std::uint32_t;
using Vec=gpg::Vector3;
constexpr U contacts=12,maxOrdered=31;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U value) { std::printf("%u ",value); }
inline void Released(U live,U disposed,U destroyed) {
    std::printf("r%u/%u/%u ",live,disposed,destroyed);
}

template<class Driver> int Run(int count) {
    using Box=typename Driver::Box;
    Driver d;
    floats::Random random{0x67e5b0};
    auto scalar=[&] { return float(int(random.Next()%2049)-1024)/128; };
    auto point=[&] { return Vec{scalar(),scalar(),scalar()}; };
    auto shape=[&](Vec c,float width) {
        const float t=scalar(),inv=1.f/(1+t*t);
        const float x=(1-t*t)*inv,z=2*t*inv;
        return Box{c,{{x,0,z},{0,1,0},{-z,0,x}},{width,width*.5f,width*2}};
    };
    for (U i=0;i<U(count);++i) {
        auto center=point();
        const float special[]={0,-0.f,5,-5,64,floats::FromBits(0x7fc00000),1,6.25f,4096,floats::FromBits(0x7f800000)};
        const float radius=i%16<10 ? special[i%16] : scalar();
        auto query=shape(center,i%11==0 ? 100.f : 1.f+.25f*float(i%18));
        for (U j=0;j<contacts;++j) {
            auto p=point();
            auto position=point();
            switch (j) {
            case 0: p=center; break;
            case 1: p=center+Vec{3,4,0}; break;
            case 2: p=center+Vec{0,0,5}; break;
            case 3: p=center+Vec{0,5.0001f,0}; break;
            case 4: position=center; break;
            case 5: position=center; p=center+Vec{0,1000,0}; break;
            case 6: p.y=floats::FromBits(0x7fc01234); break;
            // With a radius of 4096, XZ must be summed before adding Y.
            case 7: p=center+Vec{1,4096,1}; break;
            case 8: p.z=floats::FromBits(0x7f800000); break;
            default: break;
            }
            auto box=shape(position,1.f+.125f*float(j));
            gpg::Sphere sphere{position,float((j+i)%7)*.5f};
            d.Place(j,p,box,sphere,(j+i)%9);
        }
        auto n=i%32;
        U order[maxOrdered]{};
        for (U j=0;j<n;++j) order[j]=(j*5+i)%contacts;
        d.Find(order,n,center,radius,query,i%3);
        d.Release(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace queries

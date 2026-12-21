#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace rebuilders {
using U=std::uint32_t;
constexpr U actors=8,orders=3;
enum Kind { Expired,WrongOrder,WrongBlueprint,Far,Near,Boundary,Exact };
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Emit(U v) { std::printf("%x ",v); }
struct Result {
    U calls=0,cell=0;
    void Record(U packed) { ++calls;cell=packed; }
    void Show() const { Emit(calls);Emit(cell); }
};
struct Actor {
    bool dead,destroyed,building,builder;
    U length;
    Kind kind[orders];
};
struct Sample {
    U groups;
    gpg::Vector3 position;
    bool alternate;
    std::uint8_t sx,sz;
    Actor data[actors]{};
    Sample(U i,floats::Random& r) {
        auto value=[&] { return (int(r.Next()%481)-240)*.125f; };
        position={i%4 ? value():0.f,value(),value()};
        groups=i%4;
        alternate=i&4;
        sx=1+r.Next()%7;sz=1+r.Next()%7;
        for (auto& a:data) {
            U flags=r.Next();
            a.dead=(flags&7)==1;
            a.destroyed=(flags&56)==8;
            a.building=(flags&448)==64;
            a.builder=flags&512;
            a.length=r.Next()%(orders+1);
            for (Kind& k:a.kind) k=Kind(r.Next()%7);
        }
        data[0]={false,false,false,true,3,{Expired,Exact,Exact}};
        data[4]={false,false,false,true,3,{WrongBlueprint,WrongOrder,Near}};
        if (i%4==3) { position.x=0;data[1]={false,false,false,true,1,{Boundary}}; }
    }
    gpg::Vector3 Target(Kind k) const {
        auto p=position;
        p.y+=100;
        if (k==Near) { p.x+=.0006f;p.z-=.0006f; }
        if (k==Boundary) p.x+=.001f;
        if (k==Far) p.z+=.0011f;
        return p;
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    floats::Random rng{0x79a7f0};
    Driver d;
    for (U i=0;i<n;++i) {
        Emit(i);
        d.Run(Sample(i,rng));
        std::putchar('\n');
    }
    return 0;
}
} // namespace rebuilders

#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#ifdef _WIN64
#include "../src/moho/Frustum.h"
#endif

namespace fxsample {
using U=std::uint32_t;
#ifdef _WIN64
using Pose=Moho::draw::Pose;
#else
struct Pose { float rotation[4]; gpg::Vector3 position; };
#endif
using Vec=gpg::Vector3;
using Matrix=gpg::Matrix4;
using floats::Print;
static_assert(sizeof(Pose)==28 && sizeof(Matrix)==64);

struct Case {
    U kind,index;
    bool attached,refresh,second;
    int bone,other,history;
    float fraction,scale,params[7];
    Pose a[2],b[2],local[2],past[25];
    Vec dir;
    Case(U i,floats::Random& r) {
        kind=i%6;              // entity, collision beam, projectile, unit, expired, missing
        index=r.Next()%25;
        attached=i%7!=0;
        refresh=(i/6)%3!=1;
        second=(kind==0 || kind>=4) && i%5!=0;
        bone=kind==0 ? int(r.Next()%8)-2 : -1;
        other=int(r.Next()%9)-2;
        history=i%4==1 ? int(r.Next()%83)+1 : i%4==2 ? -1 : i%4==3 ? 1 : 0;
        fraction=float(int(r.Next()%21)-4)*.125f;
        scale=float(int(r.Next()%28)-5)*.125f;
        auto point=[&] { return Vec{r.Value(),r.Value(),r.Value()}; };
        auto q=[&] { return float(int(r.Next()%129)-64)/83.f; };
        auto pose=[&] { return Pose{{q(),q(),q(),q()},point()}; };
        for (auto& v:params) v=r.Value();
        for (auto& v:a) v=pose();
        for (auto& v:b) v=pose();
        for (auto& v:local) v=pose();
        for (auto& v:past) v=pose();
        dir=i%11==0 ? Vec{} : i%11==1 ? Vec{0,1,0} : i%11==2 ? Vec{0,-1,0} : point();
        if (i%31==0) params[6]=-0.f;
        if (i%81==1 && history>0) scale=floats::FromBits(0x7f800013);
        if (i%83==2 && !second) params[6]=floats::FromBits(0x7f800021);
    }
};

inline void Output(bool result,bool destroyed,bool refresh,bool separate,
                   const Pose* start,const Pose* end,float rate,const Vec* offsets) {
    std::printf("e%d%d%d%d ",result,destroyed,refresh,separate);
    Print(start[0]);Print(start[1]);
    Print(end[0]);Print(end[1]);
    Print(rate);Print(offsets[0]);Print(offsets[1]);
    std::puts("");
}
inline void Bone(unsigned who,int bone) { std::printf("b%u.%d ",who,bone); }
template<class T> int Run(int argc,char** argv) {
    const U count=argc>1 ? U(std::atoi(argv[1])):1024;
    floats::Random random{0x736920};
    T rig;
    for (U i=0;i<count;++i) {
        Case c(i,random);
        std::printf("%u ",i);
        rig.Evaluate(c);
    }
    return 0;
}
} // namespace fxsample

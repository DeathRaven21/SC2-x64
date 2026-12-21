#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

namespace depthcheck {
using U=uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Event(U kind,U a=0,U b=0,U c=0,U d=0) {
    std::printf(" %x:%x,%x,%x,%x",kind,a,b,c,d);
}
inline void Constant(const gpg::Vector4& v) {
    U words[4];
    std::memcpy(words,&v,16);
    Event(4,words[0],words[1],words[2],words[3]);
}

struct Case {
    U id,head,width,height;
    bool terrain,objects,water,visibility,postprocess,headDepth,decals,fog,states;
    bool Bit(U n) const { return (id & (1u<<n))!=0; }
    explicit Case(U i):id(i),head(Bit(9)),width(320+((i*37)%4000)),height(180+((i*41)%2200)),
        terrain(Bit(0)),objects(Bit(1)),water(Bit(2)),visibility(Bit(3)),postprocess(Bit(4)),
        headDepth(Bit(5)),decals(Bit(6)),fog(Bit(7)),states(Bit(8)) {}
    template<class Camera>
    void Set(Camera& camera) const {
        auto& inv=camera.inverseProjection;
        inv={};
        inv.row[0][0]=inv.row[1][1]=1;
        if (Bit(10)) {
            inv.row[2][2]=-float(id%1680+200);
            inv.row[3][2]=-float(id%99)*.25f;
            inv.row[3][3]=1;
        } else {
            inv.row[3][2]=-1;
            inv.row[3][3]=float(id%32+1)*.5f;
            inv.row[2][3]=1.f/float(id%1024+64)-inv.row[3][3];
        }
        U seed=8490257u+id;
        for (auto& row:camera.matrices.view.row) {
            seed=seed*1664525u+1013904223u;
            row[2]=(int(seed>>10)-2097152)*.000001f;
        }
        camera.matrices.view.row[3][2]*=900.f;
    }
};

template<class Run>
int Loop(int argc,char** argv,Run run) {
    U count=argc>1?std::atoi(argv[1]):4096;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        bool result=run(Case(i));
        std::printf(" =%d\n",result);
    }
    return 0;
}
} // namespace depthcheck
#pragma once
#include "float_fixture.h"
#include "../include/gpg/Collision.h"
#include <array>
#include <vector>

namespace light_scene {
using U=unsigned;
using floats::Print;
using floats::Bits;
using gpg::Vector3;
using gpg::Vector4;
constexpr U seconds=1700000210,millis=79424;
constexpr U owner=0x10002a,detached=0xf0000000;
struct Pose { float rotation[4]; Vector3 position; };
struct Light {
    U id;
    Vector3 position,direction;
    float radius;
    int index;
    float fadeIn,duration,fadeOut;
    unsigned entity;
    int bone;
};

template<class Frustum> void Volume(Frustum& f,float range) {
    gpg::Plane planes[]={{{1,0,0},range},{{-1,0,0},range},{{0,0,1},range},{{0,0,-1},range}};
    f.planes.resize(4,{});
    std::memcpy(const_cast<gpg::Plane*>(&f.planes[0]),planes,sizeof planes);
    f.Rebuild();
}

inline void Sample(Vector3 p,Vector3 d,float radius,float ramp,unsigned index,bool visible) {
    Print(p); Print(d); Print(radius); Print(ramp); Print(index); Print(U(visible));
}
template<class Test> int Run(U n) {
    Test host;
    for (unsigned i=0;i<n;++i) {
        std::printf("%u ",i);
        floats::Random random{0x92e104u+17*i};
        auto v=[&] {return (int(random.Next()%512)-256)*.03125f;};
        auto vec=[&] {return Vector3{v(),v(),v()};};
        int base=100+int(i)*17;
        std::vector<Light> lamps;
        const U size=i%23==0 ? 40 : 2+i%9;
        for (U j=0;j<size;++j) {
            auto id=host.Allocate();
            Print(id);
            auto p=vec();
            auto d=j==3 ? Vector3{} : vec();
            float radius=float(random.Next()%80+1)*.125f;
            int index=int(random.Next()%8);
            float in=j%3 ? .125f*(j%5) : .0005f;
            float out=j%2 ? .25f : 0;
            float hold=(i+j)%5==1 ? -1.f : .125f*float(j%4);
            lamps.push_back({id,p,d,radius,index,in,hold,out,
                             (i+j)%3==0?owner:detached,(i+j)%2?0:-1});
        }
        for (auto it=lamps.rbegin();it!=lamps.rend();++it) host.Set(*it,base);
        host.Remove(host.Allocate());
        host.Remove(1234567);
        for (U frame=0;frame<7;++frame) {
            int tick=base+int(frame)*2;
            float fraction=float((i+frame)%5)*.25f;
            if (frame==1) {
                auto copy=lamps[1];
                copy.radius*=.5f;
                copy.direction=vec();
                host.Set(copy,tick);
            }
            if (frame==2) host.Remove(lamps[0].id);
            Pose root{{.8f,0,.6f,0},vec()},child{{.6f,.8f,0,0},vec()};
            float range=i%23==0 || frame%3==1 ? 100.f : 3.f;
            bool visible=(i+frame)%7!=0;
            bool attached=(i+frame)%5!=0;
            host.Update(tick,fraction,range,visible,attached,root,child);
            for (auto& light:lamps) host.Visit(light.id);
            std::printf("|");
        }
        auto pending=host.Allocate();
        host.Clear();
        host.Visit(pending);

        // Direct edits can also arrive while a slot has no data yet.
        auto pendingEdit=host.Allocate();
        auto direct=host.Create(vec(),{.25f,0,.5f},1.25f,int(i%8),base,i&1);
        auto position=vec(),direction=i%13?vec():Vector3{};
        for (auto id:{0x120000u,pendingEdit,direct}) {
            host.Edit(id,position,direction,2+float(i%13)*.125f,-int(i%9),owner,i%2?0:-1);
            host.Visit(id);
        }
        Pose root{{1,0,0,0},vec()},child{{.8f,0,.6f,0},vec()};
        host.Update(base+1000,.25f,100,true,i%4!=0,root,child);
        host.Visit(direct);
        host.Edit(direct,{0,0,1},{0,0,0},4,7,detached,-1);
        host.Update(base+1001,.75f,100,true,true,root,child);
        host.Visit(direct);
        host.Clear();
        std::puts("");
    }
    return 0;
}
} // namespace light_scene

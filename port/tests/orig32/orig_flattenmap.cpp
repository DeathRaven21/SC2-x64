#include "creation_world.h"
#include "../flattenmap_fixture.h"

namespace flattentest {
using bvser32::Word;
struct Driver {
    sitetest::Original scene;
    U sim[0xa68/4]{},motion[nUnits][0x94/4]{},vt[0x54/4]{};
    struct Pose { float q[4];Vector3 p; };
    static void __thiscall Warp(U entity,Pose pose) {
        PrintWarp((entity-8-P(sitetest::Original::current->units))/sizeof(unit32::Unit),pose.p);
    }
    Driver() {
        std::memcpy(vt,reinterpret_cast<void*>(Word(scene.units[0].Entity())),sizeof vt);
        vt[0x50/4]=P(reinterpret_cast<void*>(Warp));
        for (auto& u:scene.units) Word(u.Entity())=P(vt);
    }
    ~Driver() {
        for (U offset:{0xa48,0xa58}) {
            U begin=sim[offset/4+1];
            if (begin) Call(0xbbc8a0,{},{begin});
        }
    }
    void Start(U i,const Board& b) {
        scene.Start(i,b);
        sim[0x8d0/4]=scene.sim.data[0x8d0/4];
        sim[0x928/4]=scene.sim.data[0x928/4];
        for (U j=0;j<nUnits;++j) {
            U f=sitetest::Flags(i,j);
            U unit=scene.units[j].Obj();
            Word(unit+0x154)=OnLayer(f);
            *reinterpret_cast<unsigned char*>(unit+0x1a9)=Destroyed(f);
            Pose pose{{1,0,0,0},sitetest::Position(i,j)};
            std::memcpy(reinterpret_cast<void*>(unit+0xa0),&pose,sizeof pose);
            motion[j][0x90/4]=0;
            Word(unit+0x758)=HasMotion(f) ? P(motion[j]):0;
        }
    }
    void Flatten(Rect2i r,float h) { Call(0x87ea20,{},{P(sim),P(&r),Bits(h)}); }
    void Finish() {
        std::printf(" m");
        for (auto& m:motion) std::printf("%u",m[0x90/4]);
        for (U offset:{0xa48,0xa58}) {
            auto* v=sim+offset/4;
            std::printf(" [");
            for (U p=v[1];p<v[2];p+=sizeof(Rect2i)) PrintRect(*reinterpret_cast<Rect2i*>(p));
            std::printf("]");
            v[2]=v[1];
        }
        PrintTerrain(scene.world.terrain.heights);
    }
};
} // namespace flattentest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    Call(0x10677f0);
    return flattentest::Run<flattentest::Driver>(argc>1 ? std::atoi(argv[1]):512);
}

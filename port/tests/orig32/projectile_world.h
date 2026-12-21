#pragma once
#include "../projlaunch_fixture.h"
#include "entity_class_world.h"

namespace projlaunch {
using namespace spawn32;
struct OriginalWorld : World {
    U dataBP[0x280/4]{0x13544b8},bp=P(dataBP);
    U teams[2][4]{},stream[0x9cc/4]{},map[0x1560/4]{},gravity[4]{};
    unsigned short tiles[33*33]{};
    U heights[4]{P(tiles),33,33};
    unit32::Unit owner;
    unit32::Entity launcher,target;
    U parent[0x3d8/4]{0x13747f4},plane[0x900/4]{};
    U camera=sim+0xa08;
    OriginalWorld() {
        Check(!vm.Run(entityclass::setup) && !vm.Run(script));
        teams[1][2]=1;
        for (U i=0;i<2;++i) armies[i]=P(teams[i]);
        Word(sim+0x8d0)=P(map);
        Word(sim+0x924)=P(stream);
        Word(sim+0xab8)=P(gravity);
        map[0]=P(heights);
        SetText(bp+8,"shot");SetText(bp+0x24,"");SetText(bp+0x40,"/projectiles/shot_proj.bp");
        SetText(bp+0x70,"/projectile.lua");SetText(bp+0x8c,"TypeClass");SetText(bp+0x1bc,"");
        Word(bp+0xac)=1;
        Word(owner.Entity()+0x194)=P(plane);
        for (U e:{owner.Entity(),launcher.Obj(),target.Obj()}) {
            Word(e+0x98)=Word(e+0xb4)=Word(e+0xd0)=Bits(1);
            Word(e+0x1a4)=sim;
        }
    }
    ~OriginalWorld() {
        for (U off:{8,0x24,0x40,0x70,0x8c,0x1bc}) Call(0x4034a0,{0,bp+off});
        if (Word(camera+4)) Call(0xbbc8a0,{},{Word(camera+4)});
        U queue=sim+0xac8,blocks=Word(queue+0x10);
        for (U i=0;i<Word(queue+0x14);++i) if (U block=Word(blocks+4*i)) Call(0xbbc8a0,{},{block});
        if (blocks) Call(0xbbc8a0,{},{blocks});
    }
    void Configure(const Sample& v) {
        map[0x1534/4]=v.water;map[0x1538/4]=Bits(5.25f);
        std::memcpy(gravity,v.gravity,12);
        Word(sim+0x920)=v.tick;
        Call(0x411510,{v.seed,0,P(stream)});
        Word(P(plane)+0x340)=Bits(v.ahead);
        Word(bp+0x1b4)=Bits(117.f);Word(bp+0x1b8)=Bits(219.f);
        std::memcpy(dataBP+0x1d8/4,v.scale,20);
        Word(bp+0x1f0)=U(v.follow)<<8;
        std::memcpy(dataBP+0x1f4/4,v.attrs,sizeof v.attrs);
        Word(bp+0x264)=U(v.lo);Word(bp+0x268)=U(v.hi);
        std::memcpy(dataBP+0x270/4,v.flags,14);
    }
};
} // namespace projlaunch
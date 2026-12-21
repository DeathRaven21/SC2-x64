#pragma once
#include "weapon_script.h"
#include "blueprint.h"
#include "unit_runtime.h"
#include "spatial_entities.h"
#include "height_map.h"
#include "../projsweep_fixture.h"

namespace projsweep {
using bvser32::Word;
struct OriginalWorld {
    script32::State vm;
    terrain32::Map heights{32,32};
    spatial32::Space space{32,32};
    U map[0x1560/4]{P(&heights)},raw[0xb40/4]{},sim=P(raw);
    U shot[0x3d8/4]{},p=P(shot),objects[n][0x3d8/4]{},spheres[n][8]{};
    U unshaped[0x3d8/4]{0x13747f4},q=P(unshaped);
    U Obj(U i) { return i==n ? q:i<n ? P(objects[i])+8:0; }
    OriginalWorld() {
        Landscape(heights);
        Word(sim+0x8d0)=P(map);
        Word(sim+0x928)=P(&space);
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        blueprint32::Run(vm,script);
        Call(0x4fb060,{},{p});
        unit32::SetupEntity(p);
        Word(p)=0x13747f4;
        Word(p+0x1a4)=sim;
        scripttask32::Attach(vm,p,"shot");
        Word(q+0x1d8)=2;Word(q+0xd0)=Bits(1);
        for (U i=0;i<n;++i) {
            U e=Obj(i);
            unit32::SetupEntity(e,i%3==0);
            if (i%3) Word(e)=i%3==1 ? 0x137bf74:0x13747f4;
            Word(e+0x1d8)=2;
            Word(e+0x1d4)=P(spheres[i]);
            space.Add(e,i%3==0 ? 0x100:i%3==1 ? 0x800:0x400);
        }
    }
    ~OriginalWorld() {
        if (Word(p+0x360)) Call(0x664000,{p+0x360,0});
        for (U i=0;i<n;++i) space.Remove(Obj(i));
        Call(0x4fb400,{},{p});
    }
    static void Put(U address,Vec v) {
        std::memcpy(&Word(address),&v,sizeof v);
    }
    void Configure(const Scene& s) {
        if (Word(p+0x360)) Call(0x664000,{p+0x360,0});
        map[0x1534/4]=s.wet;map[0x1538/4]=Bits(s.water);
        for (U j=0;j<n;++j) {
            gpg::Sphere sphere{s.centers[j],s.radius[j]};
            Vec r{s.radius[j],s.radius[j],s.radius[j]},zero{};
            gpg::AxisAlignedBox box{sphere.center-r,sphere.center+r};
            Call(0x531110,{0,P(&sphere),P(&zero)},{P(spheres[j])});
            space.Update(Obj(j),&sphere.center,&box);
        }
        Put(q+0xa8,s.other);Put(q+0xc4,s.prior);
        Put(p+0xa8,s.start);Put(p+0x1bc,s.end);
        Word(p+0x14c)=s.underwater?8:16;
        Word(p+0x3b4)=1;Word(p+0x3b8)=Obj(s.target)?Obj(s.target)+4:0;
        Word(p+0x368)=s.launcher?Obj(0)+4:0;
        Word(p+0x3a4)=U(s.projectiles)<<8|U(s.destroy)<<16|U(s.surface)<<24;
        Word(p+0x3a8)=s.entity|U(s.underwater)<<8;
        Word(p+0x39c)=Bits(s.upper);Word(p+0x3a0)=Bits(s.lower);
        Word(p+0x334)=Bits(-1);Word(p+0x38c)=0;Put(p+0x2e8,{});
        blueprint32::Run(vm,"result=''");
    }
    void Show() {
        Print(Word(p+0x334));Print(Word(p+0x38c));Print(Word(p+0x14c));
        Print((Word(p+0x3a8)>>8)&255);
        for (U k=0;k<3;++k) Print(Word(p+0x2e8+4*k));
        U i=0;
        while (i<=n && Word(p+0x360)!=Obj(i)+4) ++i;
        Print(i);
        std::printf("[%s]",blueprint32::Result(vm).c_str());
    }
};
inline void Prepare() {
    weaponvm::Prepare();
    spatial32::Prepare();
    for (U f:{0x10671e0,0x106c0c0,0x106c0a0,0x1064720,0x1079760,0x1079740}) Call(f);
}
} // namespace projsweep

#pragma once
#include "anipose.h"
#include "height_map.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "unit_weapon.h"
#include "blueprint_types.h"
#include "../aimcontrol_fixture.h"

namespace aimtest {
using namespace bvser32;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline void Set(U a,V v) { std::memcpy(reinterpret_cast<void*>(a),&v,12); }

struct Resource : scm32::Resource {
    Resource() { Check(Load("aim.scm")); }
    ~Resource() { Drop(); }
};
struct OriginalRuntime {
    Data data;
    script32::State vm;
    Resource mesh;
    pose32::Pose pose{mesh,1},previous{pose};
    unit32::Unit unit;
    unit32::Entity target;
    weaponunit32::Weapon weapon;
    terrain32::Map heights{16,16};
    U u=unit.Obj(),w=weapon.Obj(),e=target.Obj();
    U sim[0xb70/4]{0x1381b24},actor[6]{pose.p,0,previous.p,0,P(actor)+16,P(actor)+16};
    U map[0x1578/4]{P(&heights)},motion[0x130/4]{},bp[0x3c0/4]{},projectile[0x290/4]{};
    float phys[5]{0,-4.9f,0,.988f,0};
    static void RegisterTypes() {
        scripttask32::Setup();
        scm32::Prepare();
        for (U f:{0x10671e0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220,0x10756e0,
                  0x1075050,0x638f70,0x638f90,0x7dceb0,0x1074d90,0x1074e90,0xb661b0}) Call(f);
    }
    explicit OriginalRuntime(Data d) : data(d) {
        heights.Fill({0,0,17,17},0);
        heights.Fill({7,0,10,17},4);
        Word(P(sim)+0xab8)=P(phys);
        Word(P(sim)+0x8d0)=P(map);
        Word(P(sim)+0x8dc)=P(vm.wrapper);
        Call(0x795830,{u});
        Word(u)=0x13759e4;
        Word(u+0x82c)=P(actor);
        Word(u+0x1ac)=P(sim);
        Word(u+0xa0)=Bits(.8f);Word(u+0xa8)=Bits(.6f);
        Set(u+0xb0,{3,2,4});Set(u+0xcc,{3,2,4});
        Word(u+0xd8)=Bits(1);
        Word(u+0x758)=d.motion ? P(motion):0;
        Set(P(motion)+0x30,d.velocity);
        Word(e+0x98)=Bits(1);Word(e+0xd0)=Bits(1);
        Word(P(bp)+0x7c)=d.arc;
        Word(P(bp)+0xc4)=Bits(d.center);
        Word(P(bp)+0xc8)=Bits(d.range);
        Word(P(bp)+0xe8)=Bits(d.speed);
        Word(P(bp)+0xf0)=Bits(d.reduce);
        Word(P(bp)+0x118)=Bits(d.interval);
        Byte(P(bp)+0x12f)=d.lead;
        Byte(P(bp)+0x140)=d.validate;
        Byte(P(bp)+0x143)=d.yawOnly;
        U physics=P(projectile)+0x1f4;
        Byte(physics+0x82)=d.seeker;
        Byte(physics+0x89)=d.gravity;
        Word(physics+0x20)=Bits(25);
        Byte(0x1526a1f)=d.alt;
        Call(0x4fb060,{},{w+16});
        Word(w+16)=0x137b050;
        Word(w+0x44)=P(sim);
        Word(w+0x48)=P(bp);
        Word(w+0x4c)=d.hasPhysics ? P(projectile):0;
        Word(w+0x54)=u;
        Word(w+0x74)=Word(w+0x98)=~0u;
        Word(w+0x80)=Word(w+0x84)=Word(w+0x88)=Word(0x18cebbc);
        Word(w+0xb8)=Bits(d.tolerance);
        Word(w+0xcc)=Bits(40000);
        Word(w+0xd0)=0x7f800000;
        Word(w+0x10c)=257+(U(!d.validate)<<24);
        Word(w+0x198)=15;
        Call(0x7dc4d0,{0,0,P(d.active)},{w});
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        blueprint32::Run(vm,init);
        scripttask32::Attach(vm,w+16,"weapon");
    }
    void DropWeapon() {
        Call(0x664000,{w+0x60,0});
        Call(0x4034a0,{0,w+0x180});
        Call(0x4fb400,{},{w+16});
        w=0;
    }
    ~OriginalRuntime() {
        if (w) DropWeapon();
        Call(0x795840,{0,u});
    }
};
} // namespace aimtest

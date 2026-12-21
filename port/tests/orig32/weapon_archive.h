#pragma once
#include "attacker_types.h"
#include "entity_category.h"
#include "unit_runtime.h"
#include "weapon.h"

namespace weapona32 {
using namespace bvser32;
inline U weaponType,stageType,taskType;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

// Script object, stage, event and archive setup are shared with task fixtures.
inline void RegisterWeapons() {
    scripttask32::Setup();
    unit32::RegisterUnits(false,false);
    HookJump(0x47b920,reinterpret_cast<void*>(blueprint32::Once));
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (U f:{0xb5d110,0xb5d330,0xb5d770,0xb5d990,0xb5dbb0,0xb5ddd0,0xb5dff0,
              0xb5e210,0xb5e520,0xb5ea60,0xb65e60,0x1068810,0x1063ec0,0x1063f00,
              0x10655e0,0x1065600,0x10675d0,0x1067b10,0x1067cf0,0x1067d10,
              0x1067e10,0x1067e30,0x1067ff0,0x1068010,0x1068a30,0x1068a10,
              0x1069070,0x1069090,0x10690b0,0x10690d0}) Call(f);
    rules32::RegisterRules();
    category32::RegisterCategory();
    weapon32::RegisterWeapon();
    attacker32::RegisterTypes();
    for (U f:{0x106fe10,0x106fe30,0x106fe70,0x106fe90,0x107fdd0,0x1098040,
              0x1098090,0x1098220,0x107c500,0x107c520,0x107c560,0x107c580,
              0x107c5c0,0x107c5e0,0x107c620,0x107c640,0x107c680,0x107c9a0,
              0x107c9c0,0x107ca10,0xb661b0}) Call(f);
    weaponType=Lookup(0x1545264);stageType=Lookup(0x151d28c);taskType=Lookup(0x155702c);
    Word(0x18cebbc)=0x7fc00000;
}
inline void ReleaseWeapons() {
    for (U f:{0x10aef80,0x10aef50,0x10aeef0,0x10aeec0,0x10aee60,0x10af070,
              0x10aefe0,0x10af010,0x10aefb0,0x10aee30,0x10aedd0,0x10aeda0,
              0x10aed40,0x10a7720,0x10a76c0,0x10a7690,0x10a7680}) Call(f);
    attacker32::ReleaseTypes();
    scripttask32::Finish();
}

struct World {
    unit32::Unit unit;
    unit32::Entity victim;
    blueprint32::Spec spec;
    weapon32::Weapon bp{};
    alignas(8) U sim[0xc00/4]{0x1381b24};
    U shell[0x280/4]{};
    World() {
        bp.Init(spec,"gun");
        reftest::Text name;
        name.assign("shell",5);
        blueprint32::Check(Call(0x5785a0,{P(&spec),P(&name),0,0,P(shell)})==P(shell));
    }
    ~World() { Call(Slot(P(shell),2),{0,P(shell)},{0});bp.Drop(); }
    template<class A> void Bind(A& a,bool reading) {
        cmdlist32::Bind(a,reading,unit.Obj(),Lookup(0x1541984));
        cmdlist32::Bind(a,reading,victim.Obj(),Lookup(0x1543018));
        cmdlist32::Bind(a,reading,P(sim),Lookup(0x153feb4));
        cmdlist32::Bind(a,reading,P(&bp),Lookup(0x153a3dc));
        cmdlist32::Bind(a,reading,P(shell),Lookup(0x15377c0));
    }
};

inline U NewWeapon(U i) {
    U result[6]{0,0,0,0,0,1};
    if (!i) Call(0x7e1910,{},{0,0,0,P(result)});
    else Call(i%2?0x7e1920:0x7e8840,{0,0,0,0,P(result)});
    blueprint32::Check(result[0] && result[1]==weaponType && result[4]==1 && result[5]==1);
    return result[0];
}
inline U NewFireTask() {
    U ref[2]{};
    Call(0x7e7b90,{},{P(ref)});
    blueprint32::Check(ref[0] && ref[1]==taskType);
    return ref[0];
}
inline void Text(U p,const std::string& s) {
    Call(0x405770,{0,p},{P(s.data()),U(s.size())});
}
inline std::string Text(U p) {
    const auto& s=*reinterpret_cast<reftest::Text*>(p);
    return std::string(reftest::Data(s),s.size);
}
} // namespace weapona32

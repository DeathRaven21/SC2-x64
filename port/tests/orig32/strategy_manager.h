#pragma once
#include "strategy_defense.h"
#include "strategy_events.h"
#include "strategy_points.h"
#include "strategy_resources.h"
#include "strategy_team.h"

namespace strategy32::strategy {
inline U manager,archetype,intel,intels,eval,evals;
inline void Register() {
    if (!Lookup(0x152f59c)) Call(0xb5e520);
    triggers::Register();
    budgets::Register();
    resources::Register();
    RegisterDefenses();
    RegisterPoints();
    teams::Register();
    VerifyHelper(0x18e9f5c,0x967af0,0x96c3f0,0x967a60,0x968df0,0x967a90,0x967ac0);
    VerifyHelper(0x18e9f70,0x967b80,0x967ba0,0x967bc0,0x968e50,0x967bf0,0x967c20);
    for (U f:{0x10845a0,0x10845c0,0x10697c0,0x10697e0,0x1069810,
              0x1085640,0x1085660,0x10856a0,0xb661b0}) Call(f);
    manager=Lookup(0x153faf0);
    archetype=Lookup(0x1538b18);
    intel=Lookup(0x1567480);
    intels=Lookup(0x1567578);
    eval=Lookup(0x15674a8);
    evals=Lookup(0x15676e8);
    Require(manager && archetype && intel && intels && eval && evals);
}
inline void Finish() {
    for (U f:{0x10b8c60,0x10b8c30,0x10b8bd0,0x10a03e0,0x10a03b0,0x10a0350,0x10b7220,0x10b7210}) Call(f);
    teams::Finish();
    FinishPoints();
    FinishDefenses();
    resources::Finish();
    budgets::Finish();
    triggers::Finish();
}
struct Intel { U vtable,mRadar,mSonar,mLOS; Point mPosition; };
struct Eval { Point position; float priority,distance,threat; };
inline U New(U fn=0x967b00) {
    U ref[5]{};
    Call(fn,{0,0,0,0,P(ref)},{0,0,0,P(ref)});
    Require(ref[0] && ref[1]==manager && ref[4]==1);
    U p=ref[0];
    // Initialize the pointer slots the archive constructor leaves untouched.
    for (U offset:{0x4c,0x50,0x60,0x7c}) Word(p+offset)=0;
    return p;
}
inline void Drop(U p) {
    // The original destructor clears the vector without deleting its
    // elements. Resource budgets are also released outside the manager.
    for (U slot=Word(p+0x68);slot!=Word(p+0x6c);slot+=4)
        Delete(reinterpret_cast<Defense*>(Word(slot)));
    if (U budget=Word(p+0x7c)) resources::Destroy(budget);
    Call(0x96c3f0,{},{p});
}
} // namespace strategy32::strategy

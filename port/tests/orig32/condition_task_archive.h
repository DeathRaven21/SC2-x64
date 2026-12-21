#pragma once
#include "condition_item_archive.h"

namespace condition32 {
inline U task,ints,intIndex;
inline void RegisterTasks() {
    RegisterItems();
    squad32::CheckHelper(0x18e8bb4,0x928260,0x928270,0x928280,0x92b6a0,0x9282b0,0x9282e0);
    for (U f:{0x1084030,0x1084050,0xb661b0}) Call(f);
    task=Lookup(0x153fb20);
    ints=Lookup(0x1546ac0);
    intIndex=Call(Slot(ints,6),{0,ints});
    Require(task && ints && intIndex);
}
inline void FinishTasks() {
    Call(0x10b6d10);
    Call(0x10b6cb0);
    FinishItems();
}
inline void CheckType(U p) {
    U ref[2]{};
    Require(Call(Slot(p,2),{0,p})==task);
    Call(Slot(p,3),{0,p},{P(ref)});
    Require(ref[0]==p && ref[1]==task && Call(0x63c470,{},{P(ref)})==p);
}
inline void Append(U p,U e) { Call(0x92b430,{0,0,p+0x1c,0,0,P(&e)}); }
inline U CreateTask(U brain,U stage) {
    U p=Call(0xefe00e,{},{0x58});
    Word(brain+0xec)=stage;
    Word(brain+0xd0)=Call(0x927980,{},{p,brain});
    Require(Word(brain+0xd0)==p && Word(p+12));
    return p;
}
} // namespace condition32

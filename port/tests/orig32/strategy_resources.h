#pragma once
#include "strategy_budget.h"
#include "entity_set.h"

namespace strategy32::resources {
inline U manager;
inline void Register() {
    VerifyHelper(0x18e9b9c,0x956a30,0x956a40,0x956a50,0x957ad0,0x956a80,0x956ab0);
    VerifyHelper(0x18e9bc0,0x956c30,0x95b8e0,0x956ba0,0x957b90,0x956bd0,0x956c00);
    for (U f:{0x956ae0,0x957b30}) {
        U p=Call(f);
        Require(p==0x18e9bb0 && Word(p+12)==0x956b10);
        Call(f==0x956ae0?0x956b20:0x956b50);
    }
    for (U f:{0x10850e0,0x1085100,0x1085140,0x1085170,0xb661b0}) Call(f);
    manager=Lookup(0x15642f0);
    Require(manager && Call(0x952fd0)==manager);
}
inline void Finish() {
    for (U f:{0x10b8530,0x10b8500,0x10b84d0,0x10b8470}) Call(f);
}
inline U Create() {
    U ref[5]{};
    Call(0x956c30,{},{0,1,0,P(ref)});
    Require(ref[0] && ref[1]==manager && ref[4]==1);
    Word(ref[0]+0x20)=0;
    return ref[0];
}
inline void Destroy(U p) { Call(0x95b8e0,{},{p}); }
} // namespace strategy32::resources

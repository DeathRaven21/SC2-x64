#pragma once
#include "strategy_item_links.h"

namespace strategy32::items {
inline U roles[3]{};
inline void RegisterRoles() {
    VerifyHelper(0x18e96e4,0x948840,0x948890,0x9488a0,0x949f20,0x9488d0,0x948900);
    VerifyHelper(0x18e975c,0x949300,0x949350,0x949360,0x949fa0,0x949390,0x9493c0);
    VerifyHelper(0x18e97d4,0x949880,0x9498d0,0x9498e0,0x94a020,0x949910,0x949940);
    for (U f:{0x1084cc0,0x1084ce0,0x1084d20,0x1084d40,0x1084d80,0x1084da0,0xb661b0}) Call(f);
    for (U j=0;j<3;++j) {
        U t=roles[j]=Lookup(0x15662b0+44*j);
        Require(t && t==Call(0x9477a0+j*0x70) && t==Call(0x949a40+j*0x20));
    }
}
inline void FinishRoles() {
    for (U f:{0x10b7e30,0x10b7dd0,0x10b7da0,0x10b7d40,0x10b7d10,0x10b7cb0}) Call(f);
}
inline void CheckRole(U p,U j) {
    bptest::CheckObject(p,roles[j]);
    for (U k=0;k<3;++k) Require(Call(Slot(p,5+k),{0,p})==(j==k?p:0u));
}
} // namespace strategy32::items
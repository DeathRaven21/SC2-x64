#pragma once
#include "item_roles.h"

namespace strategy32::jobs {
inline U types[4]{};
inline bool ownIndices;
inline constexpr U desc[]{0x1566714,0x1564638,0x156460c,0x1564668};
inline constexpr U sizes[]{0x54,0x88,0x80,0x64};
inline constexpr U vtables[]{0x138b664,0x138b644,0x138b634,0x138b654};
inline constexpr U load[]{0x94dc70,0x94e660,0x94f3e0,0x94f6f0};
inline constexpr U save[]{0x94dc80,0x94e670,0x94f3f0,0x94f700};

inline void Register() {
    // The team registry may already own vector<unsigned>.
    ownIndices=!Lookup(0x1566330);
    if (ownIndices) Call(0x1084de0);
    items::Register();
    items::RegisterLinks();
    items::RegisterRoles();
    VerifyHelper(0x18e98b4,load[0],save[0],0x94dc90,0x94faa0,0x94dcc0,0x94dcf0);
    VerifyHelper(0x18e992c,load[1],save[1],0x94e690,0x94fb20,0x94e6c0,0x94e6f0);
    VerifyHelper(0x18e99a4,load[2],save[2],0x94f400,0x94fba0,0x94f430,0x94f460);
    VerifyHelper(0x18e9a1c,load[3],save[3],0x94f720,0x94fc20,0x94f750,0x94f780);
    for (U f:{0x1084e30,0x1084e50,0x1084e90,0x1084eb0,0x1084ef0,0x1084f10,0x1084f50,0x1084f70,0xb661b0})
        Call(f);
    for (U i=0;i<4;++i) {
        types[i]=Lookup(desc[i]);
        Require(types[i] && Word(types[i]+8)==sizes[i]);
    }
    Require(Call(0x950110)==types[0] && Lookup(0x1546cf8) && Lookup(0x152e0f8));
}
inline void Finish() {
    for (U f:{0x10b81b0,0x10b8150,0x10b8120,0x10b80c0,0x10b8090,0x10b8030,0x10b8000,0x10b7fa0})
        Call(f);
    items::FinishRoles();
    items::FinishLinks();
    items::Finish();
    Call(0x10b7e60);
    if (ownIndices) Call(0x10b7f20);
}
inline U Count(U p) { return (Word(p+0x24)-Word(p+0x20))/4; }
inline U& At(U p,U n) { return Word(Word(p+0x20)+4*n); }
inline void Append(U p,U obj) {
    Call(0x9502f0,{1},{p+0x1c,Word(p+0x24),P(&obj)});
}
inline void Clear(U p) {
    for (U i=0;i<Count(p);++i) {
        U item=At(p,i);
        if (!item) continue;
        for (U j=i+1;j<Count(p);++j) if (At(p,j)==item) At(p,j)=0;
        items::Delete(Call(Slot(item,0),{0,item}),item);
        At(p,i)=0;
    }
    Word(p+0x24)=Word(p+0x20);
}
} // namespace strategy32::jobs
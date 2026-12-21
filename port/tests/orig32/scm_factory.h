#pragma once
#include "scm_resource.h"

namespace scm32 {
using ani32::Slot;
using ani32::Lookup;

struct Registry {
    U base,root,resource,mesh;
    Registry() {
        Prepare();
        for (U f:{0x106a430u,0x106a450u,0x106a480u,0x106a4c0u,0x106a4e0u,0x106a510u,0x106a550u,
                  0x106ad30u,0x106ad50u,0x106ad70u,0x106ada0u}) Call(f);
        base=Lookup(0x153b4f8);
        root=Lookup(0x153c5e8);
        resource=Lookup(0x153b4b4);
        mesh=Lookup(0x153b4d8);
        Call(0xb661b0);
        Check(base==0x18d3af0 && root==0x18d3b58 && resource==0x18d33f0 && mesh==0x18d3478);
        Check(ani32::prefetchType==mesh && ani32::group=="models");
        Call(0x5d89c0);
        Check(ani32::active && P(ani32::active)==Word(0x18ca4f8));
        Call(0x5d8d60,{0,P(ani32::active)});
        Check(ani32::active->type==mesh && ani32::active->preload==mesh);
    }
    ~Registry() {
        U p=P(ani32::active);
        Call(0x5d8aa0,{p});
        Call(0xbbc8a0,{},{p});
        Check(!ani32::active);
        if (Word(0x193542c)&1) Call(0x10a2730);
        for (U f:{0x10a2700u,0x10a26d0u,0x10a2670u,0x10a2610u,0x10a1c10u,0x10a1be0u,
                  0x10a1b80u,0x10a1b50u,0x10a1b20u,0x10a1ac0u}) Call(f);
    }
};
} // namespace scm32

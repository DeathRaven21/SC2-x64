#pragma once
#include "abilitybp.h"
#include "statvalues.h"

namespace army32 {
using U=uint32_t;
inline void RegisterAbilities() {
    for (auto f:{0x1067d50,0x1067d70,0x1067db0,0x1067dd0,0x106b060,0x106b080,0x106b180}) Call(f);
}
inline void ReleaseAbilities() {
    for (auto f:{0x10a2ec0,0x10a2e90,0x10a2d40,0x10a2ce0,
                 0x109d2a0,0x109d240,0x109d210,0x109d200}) Call(f);
}

struct AbilityInfo {
    U vt,bp;
    int activation,cooldown,state;
    bool enabled,active;
    stats32::Text name;
    int uses,maxUses;
};
static_assert(sizeof(AbilityInfo)==0x3c);

struct AbilityVector {
    U first,last,cap,original;
    AbilityInfo item;
    AbilityVector() {
        first=last=original=P(&item);
        cap=first+sizeof(item);
    }
    AbilityVector(const AbilityVector& other) { Call(0x620390,{0,0,P(&other)},{P(this)}); }
    AbilityVector& operator=(const AbilityVector& other) {
        Call(0x6202a0,{P(this)},{P(&other)});
        return *this;
    }
    ~AbilityVector() { Reset(); }
    void Reset() { Call(0x621500,{0,0,0,0,P(this)}); }
    U Size() const { return (last-first)/sizeof(item); }
    U Capacity() const { return (cap-first)/sizeof(item); }
    void Resize(U n) {
        auto v=bvser32::Lookup(0x153cc7c);
        auto idx=Call(bvser32::Slot(v,6),{0,v});
        Call(bvser32::Slot(idx,2),{0,idx},{P(this),n});
    }
    AbilityInfo& operator[](U i) { return reinterpret_cast<AbilityInfo*>(first)[i]; }
};
static_assert(sizeof(AbilityVector)==0x4c);
} // namespace army32

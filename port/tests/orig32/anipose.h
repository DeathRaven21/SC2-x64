#pragma once
#include "scm_resource.h"

namespace pose32 {
using U=uint32_t;
using scm32::Word;
using scm32::Check;
using ani32::Slot;
using ani32::Lookup;

inline void RegisterTypes() {
    for (U f:{0x106ac70,0x106acd0,0x106ade0,0x106ae40,0x106af80,0x106af60}) Call(f);
    Check(Word(0x18d3b54)==0xff800000);
    Check(Call(0x5f49b0)==Lookup(0x153c5a4));
    Check(Call(0x5f49d0)==Lookup(0x153c5c4));
    Check(Call(0x5f4a30)==Lookup(0x153c628));
    Check(Call(0x5f4a50)==Lookup(0x153c60c));
}
inline void UnregisterTypes() {
    for (U f:{0x10a2820,0x10a2790,0x10a2580,0x10a24f0}) Call(f);
}
inline U Count(U p) { return Word(p+0x80); }
inline U Bone(U p,U index) { return Word(p+0x34)+index*100; }
inline U Flags(U bone) { return Word(bone+0x60)&255; }
struct Pose {
    U data[33]{};
    U p=P(data);
    Pose() { Check(Call(0x5fd3b0,{},{p})==p); }
    Pose(scm32::Resource& d,float scale) {
        ++d.handle.control->strong;
        Check(Call(0x5ede50,{},{p,floats::Bits(scale),d.mesh,P(d.handle.control)})==p);
        Check(Word(p)==d.mesh && Word(p+8)==d.skeleton && d.handle.control->strong==2);
    }
    Pose(const Pose& other) { Check(Call(0x5ee160,{},{p,other.p})==p); }
    ~Pose() { Call(0x5ee220,{},{p}); }
};
} // namespace pose32

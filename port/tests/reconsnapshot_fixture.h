#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace snapshot {
using U=unsigned;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline void Show(U x) { std::printf(" %x",x); }
inline U Bits(float x) { U u; std::memcpy(&u,&x,4); return u; }
struct Case {
    U trial;
    U viewer=trial%3,flags=(trial/3)%32;
    bool mobile=(trial&1)!=0,actor=(trial%4)<2,dead=(trial%5)<3;
    bool destroyed=trial%13==7,missing=trial%19==5,fake=trial%7==6;
    U Health(U index) const {
        static constexpr U bits[]{0,0x80000000,0x3eaaaaab,0xbf800000,0x7f800012,0xffbfffcb,0x7f800000};
        return bits[(trial+index)%7];
    }
};
} // namespace snapshot

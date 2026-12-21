#pragma once
#include "bvser.h"
#include "statvalues.h"

namespace sti32 {
using U=std::uint32_t;
using bvser32::Word;
using bvser32::Slot;
struct Slots { U start,exit,lookup,descriptor,helper,base,unlink,load; };
inline constexpr Slots slots[]={
    {0x106b400,0x10a3370,0x60b670,0x153d9f0,0x609ce0,0x60ac20,0x608bf0,0x60abe0},
    {0x106b7b0,0x10a3a90,0x612fc0,0x153deec,0x612e90,0x612f90,0x612c40,0x612f50},
    {0x106b880,0x10a3b60,0x6171b0,0x153e5dc,0x615b30,0x616aa0,0x6135d0,0x616a60},
    {0x106b8e0,0x10a3ba0,0,0x153a3bc,0x615b90,0x616b10,0x6138a0,0x616ad0},
    {0x106b940,0x10a3be0,0,0x1535298,0x615bf0,0x616b80,0x614e90,0x616b40}
};

inline void RegisterStates() {
    Call(0x106b3a0);
    Call(0x106b3c0);
    for (const auto& s:slots) {
        Call(s.start);
        Call(s.start+32);
    }
}
} // namespace sti32

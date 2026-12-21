#pragma once
#include "army_variable.h"
#include "blueprint_types.h"

namespace simarmy32 {
using namespace bvser32;
using blueprint32::Check;

inline void Register() { Call(0x107d9f0);Call(0x107da10); }

struct alignas(8) Army {
    U vt=0,pad=0;
    U constants[32]{};
    army32::Variable variable{};
    Army() { Check(Call(0x80b4e0,{0,0,0,0,P(this)})==P(this) && vt==0x137c734); }
    Army(const Army&)=delete;
    ~Army() {
        if (pad) Call(0x80b580,{0,P(this)});
        else Call(0x80b500,{0,P(this)},{0});
    }
};
static_assert(sizeof(Army)==0x268);
} // namespace simarmy32

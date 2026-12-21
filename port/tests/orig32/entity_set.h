#pragma once
#include "blueprint_types.h"
#include "unit_runtime.h"

namespace entityset32 {
using namespace bvser32;
inline void Register() {
    for (U fn:{0x1078a80,0x1078aa0,0x1078ae0,0x1078b00,0x1078b40,0x1078b60,0x1078ba0,
               0x107c0f0,0x107c110,0x107c150,0x107c170,0x107db10}) Call(fn);
    Call(0x764310);
}
inline void Release() {
    for (U fn:{0x10afc60,0x10aec50,0x10aebf0,0x10aebc0,0x10aeb60,0x10ad120,
               0x10ad0c0,0x10ad060,0x10ad030,0x10acfd0,0x10acfa0,0x10acf40,0x10acb70}) Call(fn);
}
struct Set {
    U link=P(this),previous=P(this);
    U start=P(values),end=start,capacity=start+16,original=start;
    U values[4]{};
    Set()=default;
    Set(const Set&)=delete;
    ~Set() { if (start!=original) Call(0xefe003,{},{start}); }
};
static_assert(sizeof(Set)==40);
} // namespace entityset32

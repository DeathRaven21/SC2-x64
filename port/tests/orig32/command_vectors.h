#pragma once
#include "bvser.h"
#include "sti_states.h"

namespace cmd32 {
using U=uint32_t;
inline void RegisterVectors() {
    for (U f:{0x1067ed0,0x1067ef0,0x106b2c0,0x106b2e0}) Call(f);
}
inline void ReleaseVectors() {
    for (U f:{0x10a3140,0x10a30e0,0x10a30b0,0x10a3080,0x109d400,0x109d3a0}) Call(f);
}
struct Vector {
    U first,end,capacity,original,small[2];
    void Init() {
        first=end=original=P(small);
        capacity=first+8;
    }
    void Reset(U f) { Call(f,{0,0,0,0,P(this)}); }
    void Resize(bool cells,U count) {
        U t=bvser32::Lookup(cells?0x153d02c:0x153cffc);
        U index=Call(bvser32::Slot(t,6),{0,t});
        Call(bvser32::Slot(index,2),{0,index},{P(this),count});
    }
    U size() const { return (end-first)/4; }
    U& operator[](U i) { return bvser32::Word(first+4*i); }
};
static_assert(sizeof(Vector)==24);
} // namespace cmd32

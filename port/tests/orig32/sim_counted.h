#pragma once
#include "vector_unwind.h"

namespace simcount32 {
using vector32::U;
using vector32::Read;
using vector32::Expect;

// A null target exercises the actual Boost control block without giving
// the deleting destructor ownership of the probe's stack storage.
inline void CheckNull(U init,U table,U destroy,U dispose,U getDeleter,U base) {
    U block[4]{},p=P(block);
    Expect(Call(init,{p},{0})==p);
    Expect(block[0]==table && block[1]==1 && block[2]==1 && !block[3]);
    Expect(Read(table)==destroy && Read(table+4)==dispose && Read(table+12)==getDeleter);
    Expect(!Call(getDeleter,{0,p},{0}));
    Call(dispose,{0,p});
    Expect(Call(destroy,{0,p},{0})==p && block[0]==0x133fcbc);
    Call(init,{p},{0});
    Call(base,{p});
    Expect(block[0]==0x133fcbc);
}
} // namespace simcount32

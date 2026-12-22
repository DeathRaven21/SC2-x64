#pragma once
#include "commanddata_fixture.h"

namespace worldselect {
inline void RequireUpgrade(bool ok) { if (!ok) std::abort(); }
inline U ExtraCount(U i,U slot) { return (i*5+slot*17)%26; }
inline U ExtraId(U i,U slot,U j) { return ((i*(slot+1))^(j*3+(j/7)))%4; }
} // namespace worldselect

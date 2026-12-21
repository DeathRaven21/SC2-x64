#pragma once
#include "aniresource_fixture.h"

namespace commandtest {
using anires::U;
using anires::Check;
inline int Result(U i) { return i%8<4 ? int(i%8):int(i*2147450881u+4321u); }
inline bool Exists(U i) { return (i%5)!=2; }
inline void Counts(int base,int derived) {
    Check(base==derived);
    std::printf("%d\n",base);
}
} // namespace commandtest

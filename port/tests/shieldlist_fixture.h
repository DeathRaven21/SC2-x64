#pragma once
#include "aniresource_fixture.h"

namespace shieldlist {
using anires::Check;
using anires::U;

inline U Count(U n) { return n%29==28 ? 141 : n*11%21; }

template<class T> T* Item(T* first,U n,U index) {
    unsigned key=(n+index*5+(index>>1))%4;
    return key==3 ? nullptr : first+key;
}
} // namespace shieldlist

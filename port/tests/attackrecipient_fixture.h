#pragma once
#include "cmdactionser_fixture.h"

namespace attackrecipient {
using anires::U;
using anires::Check;
constexpr U slots=7;
template<class T> T* Pick(T* records,U i,U j) {
    U slot=((i*13+j*5)^(i>>3))%(slots+1);
    return slot==slots ? nullptr:records+slot;
}
} // namespace attackrecipient

#pragma once
#include "cmdassistser_fixture.h"

namespace calltransser {
using anires::Check;
using anires::U;
using cmdassistser::Cases;
inline float Time(U n) { return n%7 ? float(int(n)-512)*.125f : (n&4 ? -0.f:0.f); }
inline int Retries(U n) { return int(n*97%2053)-1026; }
inline float Component(U n,U i) {
    return float(int((n*17+i*23)%191)-95)*.0625f;
}
} // namespace calltransser

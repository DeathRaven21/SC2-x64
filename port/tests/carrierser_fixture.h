#pragma once
#include "cmdassistser_fixture.h"

namespace carrierser {
using anires::Check;
using anires::U;
using cmdassistser::Cases;
using cmdassistser::Cell;
constexpr U crew=7;
inline U Count(U n) { return (n/3)%8; }
inline U Index(U n,U j) { return (n+5*j)%crew; }
inline float Component(U n,U i) {
    return (n+i)%11 ? float(int((n*73+i*89)%351)-172)*.03125f : -0.f;
}
inline int Delay(U n) { return int(n*97%1601)-800; }
} // namespace carrierser

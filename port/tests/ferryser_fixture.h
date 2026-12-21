#pragma once
#include "cmdassistser_fixture.h"

namespace ferryser {
using anires::Check;
using anires::U;
using cmdassistser::Cases;
using cmdassistser::Cell;
inline U Index(U n,U j) { return ((n>>4)+(n>>9)*j)&3; }
inline int Waypoint(U n) { return int(n*431%3201)-1600; }
inline float Coordinate(U n,U i) {
    return (n+i)%11 ? float(int((n*113+i*71)%633)-316)*.015625f : -0.f;
}
} // namespace ferryser

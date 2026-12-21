#pragma once
#include "cmdactionser_fixture.h"

namespace attackrefs {
using anires::U;
using anires::Check;
inline U Count(U i,U kind) { return (i*7+kind*11)%27; }
inline U Pick(U i,U kind,U j) { return ((i*11+3*j+kind)^(j/3))%4; }
} // namespace attackrefs

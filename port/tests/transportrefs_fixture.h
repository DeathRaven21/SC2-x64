#pragma once
#include "entityser_fixture.h"

namespace transportrefs {
using entityser::Check;
using entityser::U;
constexpr U count=7;
inline U Selected(U i,U j) { return ((i^(i>>3))+j*(i+1))%(count+1); }
inline U Items(U i) { return 1+i%23; }
} // namespace transportrefs

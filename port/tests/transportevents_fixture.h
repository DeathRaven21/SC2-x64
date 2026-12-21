#pragma once
#include "entityser_fixture.h"

namespace transportevents {
using entityser::Check;
using entityser::U;
constexpr U count=8;
inline U Value(U i) { return i%3==2 ? 0x76543210u*i:i%3; }
inline U N(U i) { return i%(count+1); }
inline U Index(U i,U j) { return (i*5+j*3)%count; }
} // namespace transportevents

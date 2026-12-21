#pragma once
#include "entityser_fixture.h"

namespace unitailinks {
using entityser::Check;
using entityser::U;
inline U Index(U i,U j) { return (i/(j==0?1:j==1?3:9)+j)%3; }
} // namespace unitailinks

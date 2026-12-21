#pragma once
#include "entityser_fixture.h"

namespace motionsymbols {
using entityser::U;
using entityser::Check;
inline int WordValue(U i,U j) {
    constexpr U fixed[]{0,1,2,3,4,0xffffffffu,0x80000000u,0x7fffffffu};
    return int(i<8?fixed[(i+j)%8]:(i*0x96534419u+0xb3199983u*j));
}
} // namespace motionsymbols

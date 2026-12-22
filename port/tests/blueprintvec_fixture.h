#pragma once
#include "aniresource_fixture.h"

namespace blueprintvec {
using anires::U;
using anires::Check;
struct Trial {
    U i;
    U Count() const { return i%9==0 ? 0:(i*7)%19+1; }
    U Existing() const { return i%3==2 ? Count()+3:Count()/2; }
    bool Present(U j) const { return ((i*7919+j*37)%11)<7; }
    bool Extra() const { return i%4==0; }
};
inline void Slot(bool present) { std::putchar(present ? 'b':'-'); }
} // namespace blueprintvec

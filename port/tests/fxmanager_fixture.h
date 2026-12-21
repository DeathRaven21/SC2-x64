#pragma once
#include "aniresource_fixture.h"

namespace fxmanager {
using anires::U;
using anires::Check;

struct Data {
    U i;
    bool HasSim() const { return i%9!=0; }
    bool Existing() const { return HasSim() && i%8 && i%3; }
    U Count() const { return HasSim() ? i%14:0; }
    bool Expired(U id) const { return (i+3*id)%7<2; }
};
} // namespace fxmanager

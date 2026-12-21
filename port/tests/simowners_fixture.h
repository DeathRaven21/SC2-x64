#pragma once
#include "aniresource_fixture.h"

namespace simowners {
using anires::Check;
using anires::U;

struct Record {
    U i;
    bool Present(U slot) const { return (i&(1u<<slot))!=0; }
    U Seed() const { return 0x79864c17u*i+0xa47u; }
    U Count() const { return (i/3)%7; }
    int Edge(U j) const { return int((Seed()+j*701u)%133u)-67; }
};
} // namespace simowners

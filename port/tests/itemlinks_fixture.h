#pragma once
#include "strategyitem_fixture.h"

namespace itemlinks {
using namespace strategyitem;
struct Sample {
    U i;
    Plan Data() const { return {i*11+9}; }
    bool ListFirst() const { return i&1; }
    U Length() const { return (i*13)%33; }
    U Pick(U k) const { return k?((k*7+i)^(k/4))%5:4; }    // null, three bound references, one owned item
};
} // namespace itemlinks

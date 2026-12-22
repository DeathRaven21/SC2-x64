#pragma once
#include "gsmtrees_fixture.h"

namespace gsmtrees {
inline std::uint64_t Time(Trial t,U n) {
    return (std::uint64_t(Bits(t.i+n,n+37))<<32)|Bits(t.i+11,n);
}
inline bool HasId(Trial t,U n) { return t.i%3==0 || (n+t.i)%4!=2; }

template<class Host> void PendingTest(Host& host,Trial t) {
    for (U n:t.Order()) host.Add(n,Time(t,n),HasId(t,n),t.Key(n));
    host.Show();
    for (U n:t.Order(1)) {
        if ((n+t.i)%4==0) continue;
        // The rejection path preserves the ID. A lost connection during
        // phase two removes the ID as well as the pending timer.
        host.Remove(n,(t.i+n)%3!=1);
    }
    host.Show();
    if (t.i%3!=1) {
        host.Clear();
        host.Show();
    }
}
} // namespace gsmtrees

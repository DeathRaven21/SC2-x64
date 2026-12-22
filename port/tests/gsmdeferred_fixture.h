#pragma once
#include "gsmtrees_fixture.h"

namespace gsmtrees {
template<class Host> void Deferred(Host& q,Trial t) {
    U sequence=0;
    auto push=[&](U count) {
        for (U j=0;j<count;++j) q.Push(Bits(t.i,sequence++)%maxPeers);
        q.State();
    };
    auto pop=[&](U count) {
        for (U j=0;j<count;++j) {
            if (!q.Empty()) std::printf(".%u",q.Front());
            q.Pop();
        }
        q.State();
    };
    pop(1);
    push(t.i%33);
    pop(t.i%21);
    push(Bits(t.i,3)%46);
    pop(Bits(t.i,1)%30);
    push(Bits(t.i,9)%387);
    if (t.i&1) pop(500);
    if (t.i%3==0) q.Clear();
    q.State();
    push(37);
    if (t.i%5) pop(560);
}
} // namespace gsmtrees

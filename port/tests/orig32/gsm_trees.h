#pragma once
#include "gsm_adapter.h"
#include "../gsmtrees_fixture.h"

namespace gsmtrees {
using gsmadapter32::B;
using gsmadapter32::Word;
struct Tree {
    U reserved=0,head=0,size=0;
    U Root() const { return Word(head+4); }
    U First() const { return Word(head); }
    U Last() const { return Word(head+8); }
    std::vector<U> Nodes(U next,U prev) const {
        std::vector<U> path;
        U v=First();
        while (v!=head) {
            Check(path.size()<size);
            path.push_back(v);
            Call(next,{0,0,P(&v)});
        }
        Check(path.size()==size);
        for (auto i=path.rbegin();i!=path.rend();++i) {
            Call(prev,{0,0,P(&v)});
            Check(*i==v);
        }
        Check(v==First());
        return path;
    }
    void Release(U cleanup) {
        Call(cleanup,{P(this)});
        Check(!head && !size);
    }
};
} // namespace gsmtrees

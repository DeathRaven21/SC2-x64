#pragma once
#include "gsmtrees_fixture.h"
#include <map>
#include <set>

namespace gsmtrees {
using Rows=std::map<U,std::set<U>>;

template<class Host> void Connections(Host& host,Trial t) {
    for (U pass=0;pass<2;++pass) {
        for (U n:t.Order(pass)) {
            if (pass && (n+t.i)%3==0) continue;
            U id=t.Key(n);
            std::vector<unsigned char> data(5);
            std::memcpy(data.data(),&id,4);
            U count=(n+t.i+pass)%9;
            for (U j=0;j<count;++j) {
                // Duplicate IDs collapse inside each replacement set.
                U key=t.Key(Bits(t.i+pass,n+j)%12);
                ++data[4];
                data.resize(data.size()+4);
                std::memcpy(data.data()+data.size()-4,&key,4);
            }
            host.Receive(id,data);
        }
        host.Show(t);
    }
}
inline void ShowRows(const Rows& rows) {
    std::printf(" |");
    for (const auto& [id,row]:rows) {
        std::printf(" %x",id);
        for (U key:row) std::printf(".%x",key);
    }
}
} // namespace gsmtrees

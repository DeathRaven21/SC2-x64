#pragma once
#include "orig32.h"
#include <cstdlib>

namespace gsmpeers {
using U=unsigned;
// Build only the read-only tree fields used by the original lookups. The
// synthetic players and peers have no sockets, addresses or platform handles.
struct Node { U left,parent,right,id,value,head,count,flags; };
struct Tree {
    Node nil{},nodes[6]{};
    U used=0;
    explicit Tree(bool outer=false) {
        nil.left=nil.parent=nil.right=P(&nil);
        reinterpret_cast<unsigned char*>(&nil)[outer?0x1d:0x15]=1;
    }
    Node& Add(U key) {
        if (used>=6) std::abort();
        auto& node=nodes[used++];
        node={P(&nil),nil.right,P(&nil),key,0,0,0,0};
        if (used==1) nil.parent=nil.left=P(&node);
        else {
            if (nodes[used-2].id>=key) std::abort();
            nodes[used-2].right=P(&node);
        }
        nil.right=P(&node);
        return node;
    }
};
} // namespace gsmpeers

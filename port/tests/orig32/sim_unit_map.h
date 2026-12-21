#pragma once
#include "orig32.h"

namespace unitmap32 {
using U=std::uint32_t;
struct Node {
    Node *left,*parent,*right;
    U key,value;
    unsigned char color=1,nil=0;
};
template<U count> struct DB {
    U proxy=0;
    Node* head=&end;
    U size=count;
    Node nodes[count]{},end{};
    Node* Make(U first,U last,Node* parent) {
        if (first==last) return head;
        U mid=(first+last)/2;
        Node* n=nodes+mid;
        n->parent=parent;
        n->left=Make(first,mid,n);
        n->right=Make(mid+1,last,n);
        return n;
    }
    DB() {
        end.nil=1;
        end.left=nodes;
        end.right=nodes+count-1;
        end.parent=Make(0,count,head);
    }
};
static_assert(sizeof(Node)==24);

} // namespace unitmap32

#pragma once
#include "blueprint.h"
#include <algorithm>
#include <deque>
#include <string_view>
#include <vector>

namespace rulecatalog {
using namespace blueprint32;
struct Node {
    Node *left,*parent,*right;
    reftest::Text name;
    void* value;
    unsigned char color,nil;
};
static_assert(sizeof(Node)==0x30);
struct Tree {
    Node head{};
    std::deque<Node> nodes;
    std::vector<Node*> order;
    void Add(const std::string& key,void* token) {
        auto* node=&nodes.emplace_back();
        node->name.assign(key.c_str(),key.size());
        node->value=token;
        order.push_back(node);
    }
    Node* Build(Node* parent,unsigned first,unsigned end) {
        if (first==end) return &head;
        unsigned mid=(first+end)/2;
        Node* node=order[mid];
        node->parent=parent;
        node->left=Build(node,first,mid);
        node->right=Build(node,mid+1,end);
        return node;
    }
    void Finish(U map) {
        std::sort(order.begin(),order.end(),[](const Node* a,const Node* b) {
            return std::string_view(reftest::Data(a->name),a->name.size)<std::string_view(reftest::Data(b->name),b->name.size);
        });
        head.nil=head.color=1;
        head.left=order.empty() ? &head : order.front();
        head.right=order.empty() ? &head : order.back();
        head.parent=Build(&head,0,order.size());
        Word(map+4)=P(&head);
        Word(map+8)=order.size();
    }
};
} // namespace rulecatalog

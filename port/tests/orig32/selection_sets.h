#pragma once
#include "user_selection.h"
#include "console_args.h"
#include <map>
#include <string>
#include <vector>

namespace orders32 {
inline void InitSnapshot(Unit& u) {
    Call(0x68ce80,{},{u.Address()+0x228});
    U head=Call(0x7b0ed0);
    *reinterpret_cast<unsigned char*>(head+0x29)=1;
    Word(head)=Word(head+4)=Word(head+8)=head;
    u.data[0x690/4]=head;
}

inline void ReleaseSnapshot(Unit& u) {
    Call(0xabdb80,{u.Address()+0x678});
    U out[2]{},head=u.data[0x690/4];
    Call(0x7a81a0,{0,0,0,0,u.Address()+0x68c,P(out)},{Word(head),head});
    Call(0xbbc8a0,{},{head});
    Call(0x620d30,{},{u.Address()+0x228});
    for (U ctrl:{u.data[0x20/4],u.data[0x28/4]}) if (ctrl) Call(0x429250,{0,ctrl});
}

inline bool RestoreGroups(SelectionView& view,const std::multimap<U,std::string>& groups) {
    struct Node {
        Node *left,*parent,*right;
        U id;
        console32::Text name;
        unsigned char color,nil;
    };
    static_assert(sizeof(Node)==0x30);
    Node head{};
    head.color=head.nil=1;
    head.parent=head.left=head.right=&head;
    std::vector<Node> nodes(groups.size());
    U count=0;
    for (const auto& [id,name]:groups) {
        auto& node=nodes[count++];
        node.left=node.right=&head;
        node.parent=head.right;
        if (head.right==&head) head.parent=head.left=&node;
        else head.right->right=&node;
        head.right=&node;
        node.id=id;
        stats32::Init(node.name,name.c_str());
    }
    U tree[3]{0,P(&head),count},owner[3]{0,2,1};
    view.data[0x558/4]=P(tree);
    view.data[0x55c/4]=P(owner);
    Call(0xa8b8a0,{},{view.Address()});
    const bool released=!view.data[0x558/4] && !view.data[0x55c/4] && owner[1]==1;
    for (auto& node:nodes) Call(0x4034a0,{0,P(&node.name)});
    return released;
}
} // namespace orders32

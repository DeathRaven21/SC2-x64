#pragma once
#include "driver_orders.h"
#include "user_queue.h"
#include "unit_command.h"

namespace orders32 {
using U=std::uint32_t;
using bvser32::Word;

struct Unit {
    U data[0x720/4]{};
    U Address() { return P(data); }
    void Init(U id) {
        data[0]=0x13a094c;
        data[0x1a8/4]=id;
        data[0x1c0/4]=0x13a09e4;
        data[0x1c8/4]=0x13a0a44;
    }
};

struct Selection {
    struct Node {
        Node *left,*parent,*right;
        U key,ptr,next;
        unsigned char color,nil;
    };
    U data[3]{0,P(&head),0};
    Node head{},nodes[4]{};
    Selection() {
        head.nil=head.color=1;
        head.parent=head.left=head.right=&head;
    }
    void Append(U unit) {
        auto* node=unit?nodes+data[2]:reinterpret_cast<Node*>(Call(0xefe00e,{},{sizeof(Node)}));
        *node=Node{&head,head.right,&head,unit,unit?unit+8:0,0,0,0};
        if (head.right==&head) {
            head.parent=head.left=node;
            node->color=1;
        } else head.right->right=node;
        head.right=node;
        ++data[2];
    }
    U Address() { return P(data); }
};

struct View {
    U data[0x600/4]{},outer[16]{},inner[2]{};
    U army[0x220/4]{},armies[1]{P(army)};
    U area[6]{0,0,0,0,256,256},flag=0,owner[3]{0,2,1};
    U Address() { return P(data); }
    View(usercmd32::Database& db,local32::Driver& driver) {
        Word(0x18ca63c)=Address();
        Word(0x18f0698)=driver.Address();
        data[0x34/4]=P(outer);
        outer[0x34/4]=P(inner);
        inner[1]=P(area);
        data[0x408/4]=P(armies);
        data[0x414/4]=db.Address();
        data[0x420/4]=P(&flag);
        data[0x424/4]=P(owner);
    }
    ~View() { Word(0x18ca63c)=Word(0x18f0698)=0; }
    void Submit(Selection& selection,cmd32::Command& order,bool clear,bool immediate) {
        Call(0xaa1290,{},{selection.Address(),P(&order),clear,immediate});
    }
};
} // namespace orders32

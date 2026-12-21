#pragma once
#include "orig32.h"
#include "../vision_fixture.h"

namespace visiontest {
struct Original {
    struct Point { float x,y; };
    struct Circle { Point center; float radius; };
    struct Box { Point center,axis[2]; float extent[2]; };
    struct Node {
        Node *parent,*first,*next;
        bool dynamic,allied;
        Circle from,to;
        Node* Parent() const { return parent; }
        Node* FirstChild() const { return first; }
        Node* NextSibling() const { return next; }
        bool Contains(const Node& n) const { return Call(0xa1b510,{P(&n),P(this)})&255; }
    };
    static_assert(sizeof(Node)==40);
    struct Output {
        Circle *begin,*end,*cap,*original;
        Circle buffer[2];
        Output() : begin(buffer),end(buffer),cap(buffer+2),original(buffer) {}
        ~Output() { if (begin!=original) Call(0xefe003,{},{P(begin)}); }
        void Dump() const {
            Print(U(end-begin)); Print(U(cap-begin));
            for (auto* c=begin;c!=end;++c) Print(*c);
        }
    };

    U data[9]{};
    U handles[520]{};
    unsigned serial;
    static void Start(U db,float width,float height) {
        Check(Call(0xa1ba50,{0,0,0,0,db})==db);
        Call(0xa1bac0,{0,0,0,0,db,0,floats::Bits(width),floats::Bits(height)});
    }
    Original(float width,float height,U i) : serial(i) { Start(P(data),width,height); }
    ~Original() {
        if (serial&1) Call(0xa1baa0,{0,P(data)});
        else Call(0xa1ba70,{0,P(data)},{0});
    }
    static Node* Get(U handle) { return *reinterpret_cast<Node**>(handle+8); }
    const Node* Root() const { return reinterpret_cast<Node*>(data[8]); }
    unsigned Capacity() const { return data[4]*500; }
    unsigned Live() const { return Capacity()-data[7]-5; }
    const auto* Slot(U i) const { return Get(handles[i]); }
    void Create(U i,Point a,Point b) {
        handles[i]=Call(0xa1bb90,{P(&b),P(&a),0,0,P(data)});
        auto* n=Get(handles[i]);
        Check(n && n->dynamic && !n->allied && n->from.center.x==a.x && n->to.center.y==b.y);
    }
    void Move(U i,Point a,Point b,float radius,bool ally) {
        Call(0xaaae60,{0,P(&b),U(ally)},{handles[i],P(&a),floats::Bits(radius)});
    }
    void Release(U i) {
        if (i%2==0) Call(0xa1b9e0,{0,handles[i]},{1});
        else {
            Call(0xa1ba20,{0,handles[i]});
            Call(0xbbc8a0,{},{handles[i]});
        }
        handles[i]=0;
    }
    void Query(float t,const Box& box) const {
        Output out;
        Call(0xa1bc20,{P(&box),P(data)},{P(&out),floats::Bits(t)});
        out.Dump();
        Call(0xa1bc40,{0,P(data),P(&out)},{floats::Bits(t)});
        out.Dump();
    }
    void Grow();
    void Clear() { for (unsigned i=0;i<520;++i) if (handles[i]) Release(i); }
};
} // namespace visiontest

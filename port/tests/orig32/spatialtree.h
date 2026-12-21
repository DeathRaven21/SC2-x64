#pragma once
#include "orig32.h"
#include "../spatialtree_fixture.h"

namespace tree {
inline U* Ptr(U value) { return reinterpret_cast<U*>(value); }
struct Original {
    U db[37]{},slots[Slots][2]{};
    Original() {
        Check(Call(0x532a30,{},{P(db)})==P(db));
    }
    ~Original() {
        for (int i=0;i<Slots;++i) Detach(i);
        Call(0x532ae0,{},{P(db)});
    }

    // The original leaf constructor leaves +0x60 untouched. The fixture
    // explicitly supplies zero for this field on newly allocated cells.
    static void InitMasks(U* n) {
        for (int i=0;i<16;++i) {
            if (n[5]) InitMasks(Ptr(Ptr(n[17])[i]));
            else Ptr(Ptr(n[21])[i])[24]=0;
        }
    }
    void Resize(int w,int h) {
        bool changed=db[29]!=U(w) || db[30]!=U(h);
        Call(0x532bf0,{0,U(h),0,0,P(db)},{U(w)});
        if (changed) for (U p=db[1];p!=db[2];p+=4) if (*Ptr(p)) InitMasks(Ptr(*Ptr(p)));
    }
    bool Has(int i) const { return slots[i][0]!=0; }
    void Attach(int i,U flags) { Call(0x532710,{P(slots[i])},{P(db),U(i+1),flags}); }
    void AttachAt(int i,U flags,const Box& box) {
        Call(0x532830,{flags,U(i+1),0,0,P(slots[i])},{P(db),P(&box)});
    }
    void Detach(int i) { Call(0x5328a0,{P(slots[i])}); }
    void Key(int i,float key) { Call(0x5327a0,{0,0,0,0,0,0,Bits(key)},{P(slots[i])}); }
    void Move(int i,const Box& box) { Call(0x5328b0,{},{P(slots[i]),P(&box)}); }
    void Refit(int i) { Call(0x532a10,{P(slots[i])}); }
    void Refresh(int i) { Call(0x531ff0,{Ptr(slots[i][1])[9]}); }

    static void List(Digest& h,U* list,U owner) {
        U count=0;
        h.Add(list[2]);
        for (U p=*Ptr(list[1]);p!=list[1];p=*Ptr(p)) {
            U* item=Ptr(p);
            Check(item[9]==owner && ++count<=Slots);
            if (owner) h.Data(item+2,6);
            h.Add(item[8]);
            h.Add(item[10]);
            h.Add(item[11]);
        }
        Check(count==list[2]);
    }
    static void Cell(Digest& h,U* cell) {
        h.Add(cell[5]);
        h.Add(cell[24]);
        h.Data(cell+6,6);
        for (int k=0;k<4;++k) List(h,cell+12+k*3,P(cell));
    }
    static void Node(Digest& h,U* node) {
        h.Data(node+1,15);
        for (int i=0;i<16;++i) {
            if (node[5]) Node(h,Ptr(Ptr(node[17])[i]));
            else Cell(h,Ptr(Ptr(node[21])[i]));
        }
    }
    void Show(int k) {
        Digest h;
        h.Data(db+29,5);
        List(h,db+34,0);
        Cell(h,db+4);
        if (db[1]!=db[2] && *Ptr(db[1])) {
            for (U mask:{0u,0x100u,0x400u,0x200u,0x800u,0x1ffu,0x20u}) {
                h.Add(Call(0x5323b0,{*Ptr(db[1]),mask})&255);
                h.Add(Call(0x531fd0,{P(db+4),mask})&255);
            }
        }
        U all=0;
        for (U p=db[1];p!=db[2];p+=4) {
            if (*Ptr(p)) { Node(h,Ptr(*Ptr(p)));++all; }
        }
        std::printf("%d %08x %u\n",k,h.word,all);
    }
};
} // namespace tree

#pragma once
#include "driver_orders.h"
#include "bvser.h"

namespace researchui32 {
using bvser32::Word;
using clients::U;
struct Database {
    U data[0xcc0/4]{};
    U Address() { return P(data); }
    explicit Database(U source) {
        if (Call(0xad1920,{},{Address(),source})!=Address()) std::abort();
    }
    ~Database() { Call(0xad19d0,{},{Address()}); }
    U Allocate() {
        U id=0;
        Call(0xad1bc0,{0,0,0,0,Address()},{P(&id)});
        return id;
    }
    U Find(U id) { return Call(0xad1c20,{0,0,0,0,Address()},{id}); }
    U Create(U id,U value,bool pending,U beat) {
        U constant[]={id,value,2*value+3};
        return Call(0xad1af0,{0,Address()},{P(constant),pending,beat});
    }
    void Erase(U* ids,U n) {
        U first=P(ids),end=first+4*n,vector[]{0,first,end,end};
        Call(0xad1c80,{},{Address(),P(vector)});
    }
    void Advance(U beat) { Call(0xad1d50,{0,0,0,0,0,Address()},{beat}); }
};
struct Army {
    U data[0x2c0/4]{};
    U queue[0x70/4]{};
    U Address() { return P(data); }
    U Queue() { return P(queue); }
    Army() {
        if (Call(0xad2c00,{},{Queue(),Address()})!=Queue()) std::abort();
        data[0x29c/4]=Queue();
    }
    ~Army() { Call(0xad2c90,{0,0,0,0,0,Queue()}); }
    void Apply(U* ids,U n) {
        U first=P(ids),end=first+4*n,vector[]{first,end,end,first};
        Call(0xad2d10,{},{Queue(),P(vector)});
    }
    void Add(U c,U beat) { Call(0xad2e80,{c,0,0,0,0,Queue()},{beat}); }
    void Clear(U beat) { Call(0xad2f00,{0,0,0,0,0,Queue()},{beat}); }
    void Remove(U c,U beat) { Call(0xad2f80,{c,0,0,0,0,Queue()},{beat}); }
    void Advance(U beat) { Call(0xad3370,{0,0,0,0,0,Queue()},{beat}); }
    U First() { return Call(0xad3300,{Queue()}); }
    U Last() { return Call(0xad3340,{Queue()}); }
    U Commands() { return Call(0xad3000,{},{Queue()}); }
    bool Contains(U c) { return (Call(0xad3420,{Queue(),0,0,0,c})&255)!=0; }
};
// One entry in the user army's technology map. The storage remains live
// through all of the order calls and is large enough for the submitted costs.
struct Technology {
    U head[19]{},node[19]{},costs[12]{};
    void Bind(Army& owner,U id,U flags=0,U count=0) {
        auto* army=owner.data;
        army[0x2a4/4]=P(head);
        army[0x2a8/4]=1;
        head[0]=head[1]=head[2]=P(node);
        head[0x48/4]=0x101;
        node[0]=node[1]=node[2]=P(head);
        node[3]=id;
        node[0x2c/4]=flags;
        node[0x30/4]=count;
        node[0x3c/4]=P(costs);
        node[0x40/4]=P(costs+count);
        node[0x44/4]=P(costs+12);
        node[0x48/4]=1;
    }
};
struct View {
    U data[0x500/4]{};
    U pointers[2]{};
    View(Database& db,local32::Driver& driver,Army* armies) {
        for (U k=0;k<2;++k) pointers[k]=armies[k].Address();
        data[0x408/4]=P(pointers);
        data[0x40c/4]=data[0x410/4]=P(pointers+2);
        data[0x418/4]=db.Address();
        Word(0x18ca63c)=P(data);
        Word(0x18f0698)=driver.Address();
    }
    ~View() { Word(0x18ca63c)=Word(0x18f0698)=0; }
    void Focus(U index) { data[0x4c0/4]=index; }
};
} // namespace researchui32

#pragma once
#include "blueprint_types.h"
#include "script_state.h"
#include "spatial_entities.h"
#include "taskcounts.h"

namespace research32 {
using namespace blueprint32;
inline void RegisterTypes() {
    for (U f:{0x1081460,0x1081480,0x10814c0,0x1081560,0x1081580,0x10815a0,0x10815c0}) Call(f);
}
inline void Prepare() {
    taskcounts32::Prepare();
    bvser32::Redirect();
    spatial32::Prepare();
    for (U f:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0}) Call(f);
    RegisterTypes();
    Call(0xb661b0);
}

struct List {
    U reserved=0,first=0,last=0,cap=0;
    U Size() const { return (last-first)/8; }
    U Get(U i) const { U owner=Word(first+8*i); return owner?owner-4:0; }
};
struct Ring {
    Ring *prev=this,*next=this;
    void Subscribe(Ring& to) {
        Call(0x8b7660,{P(this)});
        prev=to.prev;next=&to;prev->next=this;to.prev=this;
    }
    void Unsubscribe() { Call(0x8b7670,{P(this)}); }
    ~Ring() { Call(0x8b7690,{P(this)}); }
};
struct Frame {
    alignas(8) U data[0x180/4]{};
    U Obj() { return P(data); }
    ~Frame() {
        for (U offset:{0xe4,0xf4,0x104,0x114})
            if (U first=Word(Obj()+offset+4)) Call(0xbbc8a0,{},{first});
    }
};
struct World {
    alignas(8) U raw[0xaf0/4]{},commands[0xcd0/4]{};
    U armies[2][0x310/4]{};
    U entries[2]{P(armies[0]),P(armies[1])};
    U sim=P(raw),db=P(commands);
    explicit World(script32::State& vm) {
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x938)=P(entries);
        Word(sim+0x93c)=Word(sim+0x940)=P(entries+2);
        Word(sim+0x9d4)=db;
        for (U j=0;j<2;++j) {
            armies[j][0]=0x137c9bc;
            armies[j][2]=j;
            armies[j][0x268/4]=sim;
        }
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x8bc170,{},{db,sim})==db);
    }
    U Create(U id,U army,U tech,U boost,U type) {
        return Call(0x8bc3e0,{},{db,id,army,tech,boost,type});
    }
    U Find(U id) { return Call(0x8bc4b0,{0,0,0,0,db},{id}); }
    void Advance(Frame& frame,bool force) { Call(0x8bc570,{},{db,U(force),frame.Obj()}); }
    void Digest(U* out) { Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(out)}); }
    ~World() {
        Check(!Word(db+12));
        Call(0x8bc220,{},{db});
    }
};
} // namespace research32

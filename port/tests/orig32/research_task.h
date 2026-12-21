#pragma once
#include "army_research.h"
#include "research_queue.h"

namespace research32 {
inline void RegisterTaskTypes() {
    RegisterTypes();
    for (U f:{0x10816c0,0x10816e0,0x1081a10,0x1081a30,0x1081b00,0x1081b20,
              0x1081bd0,0x1081c50,0x1081c70,0x1081ca0,0x1081cc0,0x1081d00}) Call(f);
}
inline void PrepareTasks() {
    armyresearch32::Prepare();
    Call(0x407fc0);
    Call(0x408320);
    RegisterTaskTypes();
    Call(0xb661b0);
}

struct Stage {
    U value;
    explicit Stage(U sim) : value(Call(0x8bfc70,{sim})) {
        Check(value==sim+0x994);
        Call(0x408d00,{value});
    }
    void Tick() { Call(0x408ec0,{0,value}); }
    ~Stage() { Call(0x408d40,{},{value}); }
};

struct Owner {
    U army,dispatch=0;
    Queue* queue=nullptr;
    explicit Owner(U owner) : army(owner) {}
    void Init() {
        queue=new Queue();
        queue->Init(army);
        dispatch=Word(army+0x27c)=Call(0x8bf240,{},{army});
        Check(dispatch && dispatch==Call(0x80bcc0,{0,army}));
    }
    U Root() const { return dispatch-0x30; }
    void Reset() {
        if (!queue) return;
        queue->Clear();
        delete queue;
        queue=nullptr;
        Word(army+0x27c)=0;
        Call(0x8bfc60,{0,dispatch},{1});
        dispatch=0;
    }
    ~Owner() { Reset(); }
};
} // namespace research32

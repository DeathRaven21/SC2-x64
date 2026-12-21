#pragma once
#include "research_db.h"

namespace research32 {
struct Queue {
    Ring head;
    U army=0;
    List values;
    U type=0,word20=0;
    bool dirty=false;
    Queue()=default;
    Queue(const Queue&)=delete;
    Queue& operator=(const Queue&)=delete;
    void Init(U owner) {
        Check(Call(0x80b010,{},{P(this),owner})==P(this));
        Word(owner+0x278)=P(this);
        Check(Call(0x80bcb0,{0,owner})==P(this));
    }
    U Get(U i) { return Call(0x8bff40,{P(this),i}); }
    void Clear() { Call(0x8c03d0,{},{P(this)}); }
    ~Queue() {
        if (army) {
            Word(army+0x278)=0;
            Call(0x80b080,{},{P(this)});
        }
    }
};
static_assert(sizeof(Queue)==0x28);

inline void Issue(U sim,U army,U id,U tech,U boost,bool clear) {
    U order[]{id,army,tech,boost,1};
    Call(0x8c0860,{0,0,0,0,P(order)},{sim,U(clear)});
}
} // namespace research32

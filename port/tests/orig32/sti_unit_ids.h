#pragma once
#include "orig32.h"
#include "../stiunitids_fixture.h"

namespace unitids {
struct Ids {
    U *begin,*end,*cap,*original;
    U inlineIds[8];
    U Size() const { return Call(0x61df70,{0,P(this)}); }
    U Capacity() const { return Call(0x61df80,{0,P(this)}); }
    void Reset(U index) {
        Call(0x620ae0+48*(index%3),{0,0,0,0,P(this)});
        Check(begin==inlineIds && end==begin && cap==begin+8);
    }
    void Reserve(U n) { Call(0x61df50,{n,0,P(this)}); }
    void Insert(U i,const U* first,U n) { Call(0x61e130,{P(begin+i)},{P(this),P(first),P(first+n)}); }
    void Push(U id) { Call(0x7a1f40,{0,P(this),P(&id)}); }
};
static_assert(sizeof(Ids)==48);
} // namespace unitids

#pragma once
#include "bvser.h"
#include "taskcounts.h"
#include "../commandtask_fixture.h"

namespace command32 {
using bvser32::Word;
using bvser32::Slot;
using namespace commandtest;
struct Task {
    U vt,unused,deleted,thread,next,owned,padding,unit,sim;
    int state;
    int* out;
    int result;
    void Init() { Check(Call(0x651ca0,{},{P(this)})==P(this)); }
    void Drop() { Call(0x6d3e00,{},{P(this)}); }
};
static_assert(sizeof(Task)==0x30);

inline U Register() {
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (U fn:{0x407fc0,0x408320,0x1071d00,0x1071d20,0x1071d60,0xb661b0}) Call(fn);
    auto t=bvser32::Lookup(0x153e6b4);
    Check(t==0x18d9488 && Word(t+8)==0x30 && t==Call(0x61b460));
    return t;
}
inline void Finish() {
    Call(0x10a8d20);
    Call(0x10a8cf0);
    Call(0x10a8ce0);
}
} // namespace command32

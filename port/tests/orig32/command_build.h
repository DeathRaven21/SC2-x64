#pragma once
#include "commandtask.h"
#include "command_queue.h"

namespace cmdbuild32 {
using bvser32::U;
using bvser32::Word;
using bvser32::Lookup;
using anires::Check;

inline U taskType,built,simType,resultType;
inline void Register() {
    taskType=command32::Register();
    cmdqueue32::RegisterQueues(false);
    for (U f:{0x107fdd0,0x1071d80,0x1071dc0,0x1071de0,0xb661b0}) Call(f);
    cmdqueue32::FindQueues();
    simType=Lookup(0x153feb4);
    resultType=Lookup(0x15483b0);
    built=Lookup(0x15483d0);
    Check(built==0x18d9500 && simType && resultType && Word(taskType+20)==0x6d3bc0);
}
inline void Finish() {
    for (U f:{0x10a8e10,0x10a8db0,0x10a8d80,0x10b1cd0}) Call(f);
    cmdqueue32::EndQueues();
    command32::Finish();
}
inline U NewChild() {
    U ref[2]{};
    Check(Call(0x6d81b0,{},{P(ref)})==P(ref) && ref[0] && ref[1]==built);
    return ref[0];
}
} // namespace cmdbuild32

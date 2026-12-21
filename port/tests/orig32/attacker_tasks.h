#pragma once
#include "attacker_types.h"

namespace attacker32 {
// Invoke after the common task and attacker descriptors, before SER_RunHelpers.
inline void RegisterTasks() {
    for (U f:{0x106fab0,0x106fad0,0x106fb90,0x106fbb0,0x1077db0,
              0x1077f20,0x1077f40,0x1079560,0x1079580,0x10796f0,0x1079710}) Call(f);
}
inline void ReleaseTasks() {
    for (U f:{0x10adab0,0x10adb10,0x10ad8a0,0x10ad890,0x10ac7b0,0x10ac810,
              0x10ac530,0x10a72d0,0x10a7270,0x10a71e0,0x10a7180}) Call(f);
}
inline U NewTask(U type) {
    U ref[2]{};
    Call(Word(type+0x48),{},{P(ref)});
    blueprint32::Check(ref[0] && ref[1]==type);
    return ref[0];
}
} // namespace attacker32

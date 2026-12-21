#pragma once
#include "economy.h"

namespace simecon32 {
using namespace bvser32;
inline void RegisterEconomy() {
    econ32::Register();
    for (U f:{0x1080b70,0x1080b90,0x1080bd0,0x1080c10,0x1080c30,0x1080c70,0x1080cb0,0x1080cd0,0x1080d10})
        Call(f);
}
inline void FinishEconomy() {
    for (U f:{0x10b2be0,0x10b2bb0,0x10b2b50,0x10b2b20,0x10b2af0,0x10b2a90,0x10b2a60,0x10b2a30,0x10b29d0})
        Call(f);
}
} // namespace simecon32

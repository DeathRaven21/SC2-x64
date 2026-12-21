#pragma once
#include "blueprint_types.h"

namespace transport32 {
using namespace bvser32;
inline void RegisterEvents() {
    for (U f:{0x106ff30,0x106ff50,0x10700b0,0x10700d0,0x10701c0,0x10701e0}) Call(f);
}
inline void FinishEvents() {
    for (U f:{0x10a7ba0,0x10a7b70,0x10a7d50,0x10a7db0,0x10a79c0,0x10a7960,0x10a7780,0x10a7770}) Call(f);
}
} // namespace transport32

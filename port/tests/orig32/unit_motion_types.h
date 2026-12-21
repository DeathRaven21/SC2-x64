#pragma once
#include "bvser.h"

namespace motion32 {
using namespace bvser32;
inline void RegisterEnums() {
    for (U j=0;j<6;++j) {
        Call(0x107a4c0+0x60*j);
        Call(0x107a4e0+0x60*j);
    }
}
inline void FinishEnums() {
    for (U j=0;j<6;++j) {
        Call(0x10ae670-0x40*j);
        Call(0x10ae660-0x40*j);
    }
}
} // namespace motion32

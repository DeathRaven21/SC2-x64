#pragma once
#include "unit_runtime.h"

namespace unit32 {
inline void RegisterRecords() {
    for (U f:{0x1079e40,0x1079e60,0x1079ea0,0x1079ec0,0x1079f00}) Call(f);
}
inline void FinishRecords() {
    for (U f:{0x10ade00,0x10addd0,0x10add70,0x10add40,0x10adce0}) Call(f);
}
} // namespace unit32

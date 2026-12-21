#pragma once
#include "unit_records.h"

namespace unit32 {
// Caller registers std::string, float, unit records and Entity weak links.
inline void RegisterContainers() {
    for (U f:{0x107a030,0x107a070,0x107a090}) Call(f);
    Call(0x7a4aa0);
}
inline void FinishContainers() {
    for (U f:{0x10adfe0,0x10adf80,0x10adf50,0x10ae0a0,0x10ae040,0x10ae130,0x10ae190,0x10ae250}) Call(f);
}
} // namespace unit32

#pragma once
#include "sim_economy.h"

// Assumes task/script and unit RTTI have already been installed.
namespace unit32 {
using namespace bvser32;
inline void RegisterEconomyEvents() {
    for (U f:{0x1080da0,0x1080dc0,0x1080e00,0x7a9a80}) Call(f);
}
inline void FinishEconomyEvents() {
    for (U f:{0x10ae370,0x10ae310,0x10b2cc0,0x10b2c90,0x10b2c30}) Call(f);
}
} // namespace unit32

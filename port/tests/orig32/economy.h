#pragma once
#include "bvser.h"

namespace econ32 {
inline void Register() {
    for (auto entry:{0x106be30,0x106be50,0x106be90,0x106beb0,0x106bef0,0x106bf10,0x106bf50})
        Call(entry);
}
} // namespace econ32

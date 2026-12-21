#pragma once
#include "command_build.h"

namespace buildhelper32 {
using bvser32::U;
inline U build,repair;
inline void Register() {
    cmdbuild32::Register();
    for (U f:{0x1070de0,0x1070e00,0x1070e40,0x1070e60,0xb661b0}) Call(f);
    build=bvser32::Lookup(0x1547874);
    repair=bvser32::Lookup(0x1547898);
}
inline void Finish() {
    for (U f:{0x10a8570,0x10a8510,0x10a84e0,0x10a8480}) Call(f);
    cmdbuild32::Finish();
}
} // namespace buildhelper32

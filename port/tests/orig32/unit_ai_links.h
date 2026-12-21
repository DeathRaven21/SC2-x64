#pragma once
#include "blueprint_types.h"

namespace unit32 {
using namespace bvser32;
// Requires CScriptObject registration. The caller registers Unit itself.
inline void RegisterAiLinks() {
    for (U f:{0x107ebf0,0x107ec90,0x1083ea0,0x1084c60}) Call(f);
}
inline void FinishAiLinks() {
    for (U f:{0x10b7c20,0x10b69c0}) Call(f);
}
} // namespace unit32

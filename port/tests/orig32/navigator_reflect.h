#pragma once
#include "script_task.h"
#include "unit_runtime.h"
#include "blueprint_types.h"

namespace navigator32 {
using bvser32::U;
using bvser32::Word;
using bvser32::Lookup;
inline void Register() {
    scripttask32::Setup();
    unit32::RegisterUnits(false,false);
    for (U f:{0x1069960,0x1069980,0x106de20,0x106de40,0x106de80,0x106dea0,
              0x665300,0x665360,0x106dee0,0x106df00,0x106df40,0x106df60,
              0x106dfc0,0x106dfe0,0x106e020,0x106e060,0x106e080,0x106e0c0,
              0x106e400,0xb661b0}) Call(f);
}
inline void Finish() {
    for (U f:{0x10a5e30,0x10a5e00,0x10a5da0,0x10a5d70,0x10a5d40,0x10a5ce0,
              0x10a5cb0,0x10a5c50,0x10a5c20,0x10a5bc0,0x10a6010,0x10a5b90,
              0x10a5b80,0x10a5b50,0x10a5b40,0x10a08c0,0x10a08b0}) Call(f);
    scripttask32::Finish();
}
} // namespace navigator32

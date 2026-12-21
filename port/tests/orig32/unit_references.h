#pragma once
#include "unit_runtime.h"
namespace unit32 {
// Call after registering Entity and IAniManipulator.
inline void RegisterReferences() {
    for (U f:{0x106f210,0x1075880,0x107a050,0x107a0b0,0x683870}) Call(f);
}
inline void FinishReferences() {
    for (U f:{0x10adfb0,0x10adf20,0x10a6c20,0x10a6bc0,0x10ae0d0,0x10ae1f0,0x10aa800,0x10a6850}) Call(f);
}
} // namespace unit32

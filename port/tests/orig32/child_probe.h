#pragma once
#include "script_state.h"

namespace script32 {
// A LuaPlus coroutine needs a wrapper for the original game bindings.
// The wrapper roots the child while each test runs its script.
inline void ChildProbe(U parent,const char* script) {
    U wrapper[8]{};
    auto main=reinterpret_cast<const U*>(parent)[7];
    auto top=Call(0x41f670,{},{main});
    Call(0x500960,{0,parent},{P(wrapper)});
    if (Run(wrapper[7],script,"@child") || Call(0x41f670,{},{wrapper[7]}) ||
        Call(0x41f670,{},{main})!=top) std::abort();
    Call(0x46f760,{},{P(wrapper)});
}
} // namespace script32

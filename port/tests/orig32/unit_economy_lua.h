#pragma once
#include "blueprint.h"
#include "unit_runtime.h"

namespace rates32 {
using bvser32::Word;
using U=std::uint32_t;
inline void Register(script32::State& vm,bool describe=false) {
    unit32::RegisterUnits(false);
    Call(0x106be30);
    for (U f=0x107b3a0;f<=0x107b3d0;f+=16) Call(f);
    for (U f=0x107b6c0;f<=0x107b830;f+=16) Call(f);
    Call(0x107fdf0);Call(0xb661b0);
    if (describe) for (U p=Word(0x152933c);p;p=Word(p+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                    reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
    Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
    if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
    U methods[5]{};
    Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(methods)});
    blueprint32::Set(vm.Get(),methods,"unit_methods");
    blueprint32::Release(methods);
}
} // namespace rates32

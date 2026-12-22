#pragma once
#include "orig32.h"
#include <cstdlib>
#include <cstring>

namespace vector32 {
using U=std::uint32_t;
inline U Read(U p) {
    U value;
    std::memcpy(&value,reinterpret_cast<const void*>(p),4);
    return value;
}
inline void Expect(bool value) { if (!value) std::abort(); }

// Validate the original compiler's exception table without trying to
// unwind an MSVC exception through the differential runner's CRT.
inline void Cleanup(U operation,std::initializer_list<U> handlers,unsigned scanBytes=96) {
    Expect((Read(operation)&0xffffff)==0xec8b55 && (Read(operation+3)&0xffffff)==0x68ff6a);
    U thunk=Read(operation+6);
    Expect((Read(thunk)&255)==0xb8);
    U info=Read(thunk+1);
    Expect(Read(info)==0x19930522 && Read(info+12)==handlers.size());
    U block=Read(info+16);
    for (U expected:handlers) {
        Expect(Read(block+12)==1);
        U entry=Read(block+16);
        Expect(Read(entry)==0x40 && !Read(entry+4) && !Read(entry+8) && Read(entry+12)==expected);
        // Each cleanup rethrows its original exception after releasing
        // the already-constructed range or the underlying allocation.
        bool rethrow=false;
        for (U pc=expected;pc<expected+scanBytes;++pc)
            if ((Read(pc)&255)==0xe8 && pc+5+Read(pc+1)==0xf0dc2a) rethrow=true;
        Expect(rethrow);
        block+=20;
    }
}
inline void LengthError(U helper) {
    auto* message=reinterpret_cast<const char*>(Read(helper+33));
    Expect(!std::strcmp(message,"vector<T> too long"));
    U info=Read(helper+90);
    U types=Read(info+12);
    Expect(Read(types)==3);
    U type=Read(Read(types+4)+4);
    Expect(!std::strcmp(reinterpret_cast<const char*>(type+8),".?AVlength_error@std@@"));
    Expect(helper+112+Read(helper+108)==0xf0dc2a);
}
} // namespace vector32
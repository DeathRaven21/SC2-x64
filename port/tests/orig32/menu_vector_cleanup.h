#pragma once
#include "vector_unwind.h"

namespace menu32 {
using vector32::U;
// The original UI vector operations have zero-flag catch-all entries.
inline void Cleanup(U operation,std::initializer_list<U> handlers) {
    using vector32::Read;
    U thunk=Read(operation+6);
    vector32::Expect((Read(thunk)&255)==0xb8);
    U info=Read(thunk+1);
    vector32::Expect(Read(info)==0x19930522 && Read(info+12)==handlers.size());
    U block=Read(info+16);
    for (U handler:handlers) {
        U entry=Read(block+16);
        vector32::Expect(Read(block+12)==1 && !Read(entry) && !Read(entry+4) && !Read(entry+8));
        vector32::Expect(Read(entry+12)==handler);
        bool rethrown=false;
        for (U pc=handler;pc<handler+80;++pc)
            if ((Read(pc)&255)==0xe8 && pc+5+Read(pc+1)==0xf0dc2a) rethrown=true;
        vector32::Expect(rethrown);
        block+=20;
    }
}
} // namespace menu32

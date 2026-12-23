#pragma once
#include "vector_unwind.h"

// The HUD's VC8 catch-all descriptors use zero adjectives. Confirm the
// landing pad and cleanup/rethrow call destinations from the original
// function info without crossing CRT boundaries with an exception.
namespace hud32 {
struct Handler { unsigned pc,cleanup; };
inline void Cleanup(unsigned at,std::initializer_list<Handler> handlers) {
    using vector32::Read;
    using vector32::Expect;
    Expect((Read(at)&0xffffff)==0xec8b55 && (Read(at+3)&0xffffff)==0x68ff6a);
    unsigned thunk=Read(at+6);
    Expect((Read(thunk)&255)==0xb8);
    unsigned info=Read(thunk+1),block=Read(info+16);
    Expect(Read(info)==0x19930522 && Read(info+12)==handlers.size());
    for (auto [pc,cleanup]:handlers) {
        unsigned desc=Read(block+16);
        Expect(Read(block+12)==1 && !Read(desc) && !Read(desc+4) && !Read(desc+8));
        Expect(Read(desc+12)==pc);
        bool cleaned=false,rethrown=false;
        for (unsigned a=pc;a<pc+96;++a) if ((Read(a)&255)==0xe8) {
            auto target=a+5+Read(a+1);
            cleaned|=target==cleanup;
            if (target==0xf0dc2a) { rethrown=true;break; }
        }
        Expect(cleaned && rethrown);
        block+=20;
    }
}
} // namespace hud32

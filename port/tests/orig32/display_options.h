#pragma once
#include "bvser.h"
#include "statvalues.h"
#include <cstdlib>

namespace displayoptions32 {
using bvser32::Word;
using U=std::uint32_t;
using Text=stats32::Text;
struct Group {
    U init,data,count,finish;
    Text& At(U n) const { return reinterpret_cast<Text*>(data)[n]; }
};
inline constexpr Group groups[]{
    {0x10944f0,0x152bbe0,5,0x10c0d80}, {0x10945f0,0x152bc6c,2,0x10c0da0},
    {0x1094670,0x152bca8,3,0x10c0dc0}, {0x1094720,0x152bd00,4,0x10c0de0},
    {0x10947f0,0x152bd70,5,0x10c0e00}, {0x10948f0,0x152bdfc,2,0x10c0e20},
    {0x1094960,0x152be38,4,0x10c0e40}, {0x1094a20,0x152bea8,3,0x10c0e60}
};
inline U callback;
inline int __cdecl AtExit(U address) { callback=address;return 0; }
inline void Require(bool ok) { if (!ok) std::abort(); }

struct Aliases {
    Aliases() {
        HookJump(0xefdfec,reinterpret_cast<void*>(AtExit));
        for (const auto& g:groups) {
            callback=0;
            Call(g.init);
            Require(callback==g.finish && !g.At(g.count-1).size);
        }
        HookJump(0xefdfec,reinterpret_cast<void*>(bvser32::AtExit));
    }
    ~Aliases() {
        for (unsigned i=8;i;--i) {
            auto& g=groups[i-1];
            Call(g.finish);
            for (U j=0;j<g.count;++j) Require(!g.At(j).size && g.At(j).capacity==15);
        }
    }
    Aliases(const Aliases&)=delete;
    // Each initializer has one cleanup for each constructed non-sentinel
    // string. Verify its metadata and run the original cleanups in reverse.
    void Unwind() {
        for (const auto& g:groups) {
            U thunk=Word(g.init+9);
            U info=Word(thunk+1);
            Require(Word(info)==0x19930522 && Word(info+4)==g.count-1);
            U actions=Word(info+8);
            for (U j=g.count-1;j;--j) {
                U slot=j-1;
                U entry=actions+8*slot;
                Require(Word(entry)==slot-1 && g.At(slot).size);
                auto& text=g.At(slot);
                const char* value="long alias used for ownership";
                Call(0x405770,{0,P(&text)},{P(value),U(std::strlen(value))});
                Require(text.capacity>=16);
                Call(Word(entry+4));
                Require(!text.size && text.capacity==15 && !text.small[0]);
                for (U k=0;k<slot;++k) Require(g.At(k).size);
            }
        }
    }
};
} // namespace displayoptions32

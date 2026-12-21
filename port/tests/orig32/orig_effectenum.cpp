#include "blueprint_types.h"
#include "statvalues.h"
#include "../effectenum_fixture.h"

namespace effectenum {
using bvser32::Word;
using bvser32::Slot;
struct Original {
    inline static U types[4]{};
    static void Setup() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        for (U f:{0xb5d550,0x10808e0,0x1080900,0x1080920,0x1080940,0xb661b0}) Call(f);
        constexpr U descriptors[]{0x154d600,0x154d5dc,0x154d5bc,0x155e6ec};
        constexpr U lookup[]{0x755f90,0x755f70,0x755f50,0};
        for (U k=0;k<4;++k) {
            U t=types[k]=bptest::Describe(descriptors[k],4);
            Check(Call(Slot(t,8),{0,t})==t && !Word(t+28) && !Word(t+20));
            if (lookup[k]) Check(Call(lookup[k])==t && Call(lookup[k])==t);
            Prefix(k,reinterpret_cast<const char*>(Word(t+0x64)));
            for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
                Token(k,int(Word(p)),reinterpret_cast<const char*>(Word(p+4)));
        }
    }
    static bool Lookup(U k,const std::string& text,int& result) {
        Regs regs{};
        regs.edi=types[k];
        return Call(0xb5cdc0,regs,{P(text.c_str()),P(&result)})&255;
    }
    static std::string Lexical(U k,int value) {
        U t=types[k],ref[]{P(&value),t};
        stats32::Text text{};
        Call(Slot(t,4),{0,t},{P(&text),P(ref)});
        return stats32::Take(text);
    }
    static void Finish() {
        for (auto t:types) for (U f:{Slot(t,2),Slot(t,2)+32}) {
            U tmp[30]{};
            Call(0x41f430,{},{P(tmp)});
            tmp[0]=Word(t);
            Call(f,{0,P(tmp),0,0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
        for (U f:{0x10b2790,0x10b2780,0x10b2770,0x10b2760}) Call(f);
        for (auto t:types) Check(Word(t)==0x131f4a4);
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return effectenum::Cases<effectenum::Original>(argc,argv);
}

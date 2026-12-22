#include "blueprint_types.h"
#include "statvalues.h"
#include "../uiaction_fixture.h"

namespace uiaction {
using bvser32::Word;
using bvser32::Slot;
struct Original {
    inline static U t=0;
    static void Setup() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        for (U f:{0xb5d550,0x108a120,0xb661b0}) Call(f);
        t=bptest::Describe(0x156da08,4);
        Check(t==0x18ed500 && Call(Slot(t,8),{0,t})==t && !Word(t+28) && !Word(t+20));
        prefix=reinterpret_cast<const char*>(Word(t+0x64));
        for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
            Token(int(Word(p)),reinterpret_cast<const char*>(Word(p+4)));
    }
    static bool Lookup(const std::string& text,int& result) {
        Regs regs{};
        regs.edi=t;
        return Call(0xb5cdc0,regs,{P(text.c_str()),P(&result)})&255;
    }
    static std::string Lexical(int value) {
        U ref[]{P(&value),t};
        stats32::Text text{};
        Call(Slot(t,4),{0,t},{P(&text),P(ref)});
        return stats32::Take(text);
    }
    static Point Round(float x,float y) {
        float point[]{x,y};
        Point result{};
        Check(Call(0xa21af0,{P(&result),P(point)})==P(&result));
        return result;
    }
    static void Finish() {
        for (U f:{0xa21740,0xa21760}) {
            U tmp[30]{};
            Call(0x41f430,{},{P(tmp)});
            tmp[0]=Word(t);
            Call(f,{0,P(tmp),0,0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
        }
        Call(0x10bbdc0);
        Check(Word(t)==0x131f4a4);
    }
};
} // namespace uiaction
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return uiaction::Run<uiaction::Original>(argc,argv);
}

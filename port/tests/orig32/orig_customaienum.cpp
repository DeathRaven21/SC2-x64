#include "bvser.h"
#include "statvalues.h"
#include "../customaienum_fixture.h"

namespace customaienum {
using bvser32::Word;
using bvser32::Slot;
static U types[2];
struct Original {
    static void Setup() {
        bvser32::Redirect();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        Call(0xb5d550);
        Call(0x1092df0);Call(0x1092e10);
        for (U i=0;i<2;++i) {
            U t=types[i]=bvser32::Lookup(i?0x15778a4:0x1577880);
            Check(t && Call(Slot(t,8),{0,t})==t && !Word(t+0x1c) && !Word(t+0x14));
            Describe(i,reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})),
                     reinterpret_cast<const char*>(Word(t+0x64)),Word(t+8),Word(t+12));
            for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
                Token(i,reinterpret_cast<const char*>(Word(p+4)),int(Word(p)));
        }
        Check(Call(0xc446e0)==types[0] && Call(0xc446e0)==types[0]);
    }
    static void Finish() {
        for (U i=2;i--;) {
            U t=types[i];
            for (U mode=0;mode<2;++mode) {
                U tmp[30]{};
                Call(0x41f430,{},{P(tmp)});
                tmp[0]=Word(t);
                if (mode) Call(Slot(t,2)+0x50,{},{P(tmp)});
                else Check(Call(Slot(t,2),{0,P(tmp)},{0})==P(tmp));
                Check(tmp[0]==0x131f4a4);
            }
            Call(i?0x10c0730:0x10c06f0);
            Check(Word(t)==0x131f4a4 && !Word(t+0x6c));
        }
    }
    static void Reference(U i) {
        U p=i%3?P(&i):0,ref[]{0,0,0x12345678};
        Check(Call(0xc43c30,{},{P(ref),p})==P(ref));
        Check(ref[0]==p && ref[1]==types[0] && ref[2]==0x12345678);
    }
    static std::string Difficulty(int i) {
        stats32::Text name{};
        Check(Call(0xc32dd0,{},{P(&name),U(i)})==P(&name));
        return stats32::Take(name);
    }
    static bool Parse(U k,const std::string& text,int& result) {
        U t=types[k],ref[]{P(&result),t};
        return Call(Slot(t,5),{0,t},{P(ref),P(text.c_str())})&255;
    }
    static std::string Lexical(U k,int value) {
        U t=types[k],ref[]{P(&value),t};
        stats32::Text str{};
        Call(Slot(t,4),{0,t},{P(&str),P(ref)});
        return stats32::Take(str);
    }
};
} // namespace customaienum

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return customaienum::Run<customaienum::Original>(argc,argv);
}
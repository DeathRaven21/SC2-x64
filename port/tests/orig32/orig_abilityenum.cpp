#include "bvser.h"
#include "statvalues.h"
#include "../abilityenum_fixture.h"

namespace abilityenum {
using namespace bvser32;
static U types[4];
static void Init() {
    Redirect();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    Call(0xb5d550);
    const U descriptors[]={0x1534ebc,0x1534ee4,0x1534f18,0x1534f48};
    for (unsigned k=0;k<4;++k) {
        Call(0x1068090+32*k);
        const U t=types[k]=Lookup(descriptors[k]);
        Check(t && Call(Slot(t,8),{0,t})==t && !Word(t+0x64));
        const auto name=reinterpret_cast<const char*>(Call(Slot(t,3),{0,t}));
        std::printf("%s %d %d",name,int(Word(t+8)),int(Word(t+12)));
        for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8) {
            const auto text=reinterpret_cast<const char*>(Word(p+4));
            std::printf(" %d=%s",int(Word(p)),text);
            tokens[k].push_back({int(Word(p)),text});
        }
        std::putchar('\n');
    }
}
static void Finish() {
    for (U k=4;k--;) {
        U temp[30]{};
        Call(0x41f430,{},{P(temp)});
        temp[0]=Word(types[k]);
        Check(Call(Slot(types[k],2),{0,P(temp)},{0})==P(temp) && temp[0]==0x131f4a4);
        Call(0x109d5e0+16*k);
        Check(!Word(types[k]+0x6c) && Word(types[k])==0x131f4a4);
    }
}
static std::string Lexical(unsigned k,int value) {
    U t=types[k],ref[]={P(&value),t};
    stats32::Text text{};
    Call(Slot(t,4),{0,t},{P(&text),P(ref)});
    return stats32::Take(text);
}
static bool Parse(unsigned k,const std::string& text,int& value) {
    U t=types[k],ref[]={P(&value),t};
    return Call(Slot(t,5),{0,t},{P(ref),P(text.c_str())})&255;
}
} // namespace abilityenum

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return abilityenum::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}

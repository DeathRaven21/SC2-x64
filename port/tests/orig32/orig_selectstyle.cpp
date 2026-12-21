#include "script_state.h"
#include "bvser.h"
#include "../selectstyle_fixture.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace selectstyle;
    using bvser32::Word;
    script32::Runtime runtime;
    bvser32::Redirect();
    script32::State vm;
    Word(0x18ca654)=P(vm.wrapper);
    Call(0x1089d50);
    int result=Run(argc,argv,[&](const std::string& code) {
        if (vm.Run(code.c_str(),"@indicator")) std::abort();
        U object=0;
        Call(0xa06a30,{0,0,0,0,0,P(&object)});
        if (vm.Top()) std::abort();
        for (U a:{0x1526884,0x1526888,0x152688c,0x1526898,0x1526890,0x1526894}) Print(Word(a));
        Print(Word(0x18ca5b5)&255);Print(Word(0x18ca5c4));
        Print(Word(0x152689c));Print(Word(0x18ca5cb)&255);
        U text=Word(0x152a41c)>=16 ? Word(0x152a408) : 0x152a408;
        std::printf("%s",reinterpret_cast<const char*>(text));
    });
    Call(0x10bbad0);
    Word(0x18ca654)=0;
    return result;
}
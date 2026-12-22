#include "ui_dialog.h"
#include "../dialoglua_fixture.h"

namespace dialoglua {
using campaignmenu::Word;
void __cdecl Exit() { std::printf(" exit"); }
void __cdecl Restart() { std::printf(" restart"); }
void __cdecl Summary() { std::printf(" summary"); }
struct Original : uidialog::Original {
    script32::State vm;
    explicit Original(uidialog::Case t) : uidialog::Original(t) {}
    void Run(U i,const std::string& code) {
        campaignmenu::wrapper=P(vm.wrapper);
        U form=Word(0x1528298);
        Check(form==0x18f71ec && Word(form+20)==0xc88c60 && !Word(form+16));
        if (!i) std::printf(" %s %s %s",reinterpret_cast<const char*>(Word(form+4)),
                            reinterpret_cast<const char*>(Word(form+8)),reinterpret_cast<const char*>(Word(form+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Initialize();
        Check(!vm.Run(code.c_str(),"@dialog") && !vm.Top());
        auto L=vm.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Dump();
        Press(0);Press(1);Press(2);
        Shutdown();
    }
};
} // namespace dialoglua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    uidialog::Redirect();
    HookJump(0xac1100,reinterpret_cast<void*>(campaignmenu::State));
    HookJump(0xaf0070,reinterpret_cast<void*>(dialoglua::Exit));
    HookJump(0xa81390,reinterpret_cast<void*>(dialoglua::Restart));
    HookJump(0xbc0c40,reinterpret_cast<void*>(dialoglua::Summary));
    HookJump(0xbbb800,reinterpret_cast<void*>(std::realloc));
    Call(0x1066560);
    Call(0x1093c70);
    return dialoglua::Run<dialoglua::Original>(argc,argv);
}
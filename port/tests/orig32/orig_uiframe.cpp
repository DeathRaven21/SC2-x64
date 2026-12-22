#include "maui_frame.h"
#include "console.h"
#include "../uiframe_fixture.h"

namespace mauitest {
struct Original : FrameRoot {
    U slots[25]{},owner[17]{P(slots)},heads[6]{},view[0x550/4]{},army=0,player=0;
    static void __thiscall UnderCursor(U* self) {
        Call(0x999ec0,{0,0,0,0,0,self[13]},{self[14],self[15]});
    }
    void Start(const Plan& p) {
        if (!p.n) for (auto cmd:commands) {
            auto* c=console32::FindCommand(cmd.name);
            Check(c);
            std::printf("%s %s\n",c->name,c->help);
        }
        slots[24]=P(reinterpret_cast<void*>(UnderCursor));
        owner[2]=P(heads);
        owner[3]=P(heads+6);
        owner[12]=userVM;
        owner[13]=RootPtr();
        owner[14]=Bits(p.X());
        owner[15]=Bits(p.Y());
        if (p.Primary()) std::memcpy(heads,frame,8);
        if (p.Secondary()) std::memcpy(heads+4,frame,8);
        view[0x4c0/4]=p.Focus();
        view[0x408/4]=P(&player);
        view[0x40c/4]=P(&player+1);
        army=p.Id();
        player=p.Army()?P(&army):0;
        Word(0x18ca63c)=p.Session()?P(view):0;
        Word(0x18ca5d0)=P(owner);
    }
    void CommandText(const char* cmd) {
        int top=vm.Top();
        console32::ExecuteCommand(cmd);
        Check(vm.Top()==top);
    }
    void Stop() {
        Word(0x18ca63c)=Word(0x18ca5d0)=0;
        Check(Word(frame[1]+4)==1);
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    mauitest::PrepareFrame();
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    for (auto cmd:mauitest::commands) Call(cmd.init);
    int result=mauitest::Compare<mauitest::Original>(argc>1?std::atoi(argv[1]):256);
    for (auto cmd:mauitest::commands) {
        Call(cmd.exit);
        mauitest::Check(!console32::FindCommand(cmd.name));
    }
    console32::FinishCommands();
    mauitest::FinishFrame();
    return result;
}

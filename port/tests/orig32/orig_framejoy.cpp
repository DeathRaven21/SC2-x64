#include "maui_frame.h"
#include "../framejoy_fixture.h"

namespace mauitest {
static_assert(sizeof(JoySample)==64);
static void __cdecl ProfileStart() {}
static void __stdcall ProfileEnd(U) {}
static bool consume;
static bool __thiscall Scene(void*,U* e) {
    Trace(e[0],e[6],e[2],e[3],e[8],e[14],e[10],e[13]&255,e[11],e[12],e[1],e[9]!=0);
    return consume;
}
static void __thiscall ReleaseDrag(void*,U* e) { std::printf("release %u ",e[6]); }
static void __thiscall CancelDrag(void*) { std::printf("cancel "); }
struct Original : FrameRoot {
    void Submit(Route route,JoySample& e) {
        U label=Call(0x983d70,{0,RootPtr(),RootPtr()});
        Check(label);
        Call(0x9a4d80,{0x18ebfdc,route.Focus()?label:0});
        U target[0x58/4]{},session[0x34/4]{};
        Word(0x18ca5d0)=P(session);
        Word(0x18f252c)=route.Scene()?P(target):0;
        Byte(0x18f25ac)=route.Disabled();
        target[0x54/4]=route.Mode();
        consume=route.Consume();
        U table[5]{},drag[]{P(table),0},event[15]{};
        table[3]=P(reinterpret_cast<void*>(ReleaseDrag));
        table[4]=P(reinterpret_cast<void*>(CancelDrag));
        if (route.Drag()) {
            event[6]=e.button;
            Call(0x98d580,{0,0,0,0,P(drag),0},{P(event)});
        }
        U handler=joystick[0x34/4];
        Check(Slot(handler,1)==0x9b7b00);
        Call(Slot(handler,1),{0,handler},{P(&e)});
        if (route.Drag()) Call(0x98d580,{},{0});
        Call(0x9a4d80,{0x18ebfdc,0});
        Word(0x18f252c)=Word(0x18ca5d0)=0;
        Byte(0x18f25ac)=0;
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace mauitest;
    PrepareFrame();
    HookJump(0x5190e0,reinterpret_cast<void*>(ProfileStart));
    HookJump(0x5191a0,reinterpret_cast<void*>(ProfileEnd));
    HookJump(0xb11c10,reinterpret_cast<void*>(Scene));
    U owner=0,backend=Call(0xefe00e,{},{0x34});
    Check(Call(0x9b6fb0,{0,0,0,0,backend},{P(&owner)})==backend);
    Check(Word(backend+0x30)==P(&owner) && Word(backend+0x28)==0x1392994);
    Call(0x9b93a0,{0,backend+0x28},{1});
    int result=JoyCases<Original>(argc,argv);
    FinishFrame();
    return result;
}

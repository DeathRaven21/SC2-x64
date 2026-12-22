#include "maui_control.h"
#include "entity_catch.h"
#include "../mauidraglua_fixture.h"

namespace mauitest {
using namespace maui32;
static U userVM;
static void __cdecl Warning(const char*,...) {}
static U __cdecl UserState() { return userVM; }
static U __stdcall Pointer(U window) { Check(window==4321);Capture(true);return 0; }
static U __stdcall ReleasePointer() { Capture(false);return 1; }
struct Original : State {
    U frame[0x14c/4]{},joystick[0x94/4]{},view[0x10c/4]{};
    Original() {
        userVM=P(vm.wrapper);
        Word(0x18ebfe4)=P(joystick);
        Call(0x10869a0);
        Call(0x10869d0);
        Bind();
        Run(frameScript);
        U table[5]{};
        Global(table,"frame");
        Check(Call(0x999a30,{},{P(frame),P(table)})==P(frame));
        Release(table);
        view[0x108/4]=4321;
        Word(frame[0x140/4]+0x2c)=P(view);
    }
    ~Original() {
        Delete(P(frame));
        Call(0x10b9800);
        Call(0x10b97e0);
        Word(0x18ebfe4)=userVM=0;
    }
    void Trace() { Status(Call(0x98d560)!=0,int(Call(0x98d570))); }
    void Update(int x,int y,float a,float b) {
        U d=Call(0x98d560),c=d-0x34;
        Check(d && Word(c)==0x138e25c && Word(d)==0x138e270);
        U ref[2]{};
        Call(0x98d3f0,{0,c},{P(ref)});
        Check(ref[0]==c && ref[1]==0x18eadd0 && Word(ref[1]+8)==0x3c);
        Check(!std::strcmp(reinterpret_cast<const char*>(Call(0x98d4a0)),"CMauiLuaDragger"));
        Call(Slot(d,1),{0,d},{U(x),U(y)});
        U event[15]{};
        Call(0x983120,{P(event)});
        event[2]=Bits(a);event[3]=Bits(b);
        Call(Slot(d,2),{0,d},{P(event)});
        Call(Slot(d,3),{0,d},{P(event)});
    }
    void Drop() {
        U d=Call(0x98d560);
        U link[]{d+4,Word(d+4)};
        Word(d+4)=P(link);
        Call(Slot(d,0),{0,d},{1});
        Check(!link[0] && !link[1]);
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::Prepare();
    Call(0x9996a0);
    Call(0x1086bc0);
    for (unsigned fn:{0x1086090,0x10860b0,0x10860c0,0x10860e0,0x10860f0,0x1086100,0x1086110}) Call(fn);
    Call(0xb661b0);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(&mauitest::Warning));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    HookJump(0xac1100,reinterpret_cast<void*>(&mauitest::UserState));
    SetImport(0x10c5894,reinterpret_cast<void*>(&mauitest::Pointer));
    SetImport(0x10c5898,reinterpret_cast<void*>(&mauitest::ReleasePointer));
    unsigned temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=maui32::Word(0x18eadd0);
    mauitest::Check(Call(0x98d4b0,{0,P(temp)},{0})==P(temp));
    entitycatch32::CheckHandler(0x144fa84,0x98e154,0x98e11c);
    int rc=mauitest::Cases<mauitest::Original>(argc,argv);
    Call(0x10b9540);
    Call(0x10b94e0);
    Call(0x10b9980);
    Call(0x10b9660);
    maui32::Finish();
    return rc;
}

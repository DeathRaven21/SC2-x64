#include "camera_script.h"
#include "camera.h"
#include "../cammethod_fixture.h"
#include <windows.h>
#include <new>

namespace cammethods {
using namespace bvser32;
static bool cinematic;
static int __stdcall NIS(U) { return cinematic; }
U priorCore,priorSim;
void Setup() {
    camerascript32::Setup();
    Call(0x5046e0);
    Call(0x1066630);
    Check(Call(0x9c8f60)==0x1577eac);
    Call(0x10881c0);
    priorCore=Word(0x1528288);
    priorSim=Word(0x152933c);
    Call(0x1087ea0);
    Call(0x1087eb0);
    for (U p=0x1087f00;p<=0x1088090;p+=16) if (p!=0x1088040) Call(p);
    Call(0x10881a0);
    Call(0x10881b0);
}
struct Original : camerascript32::Camera {
    alignas(16) U session[0x600/4]{},army[0x200/4]{},owner=P(army);
    U grid[3]{0,257,257},map[0x1578/4]{P(grid),0,0,0,256,256};
    U timeFn=P(reinterpret_cast<void*>(Time)),clock[2]{P(&timeFn)};
    U head[2]{P(head),P(head)};
    camera32::Camera* secondary=new(raw+0x60/4) camera32::Camera;
    camera32::Camera* eye=new(raw+0x5e8/4) camera32::Camera;

    static float __thiscall Time(U* self) { return floats::FromBits(self[1]); }
    static void Flag(U p,bool value) { *reinterpret_cast<unsigned char*>(p)=value; }
    explicit Original(const Trial& t):Camera("WorldCamera") {
        U L=state.Get(),w=P(state.wrapper),methods[5]{};
        for (U b=Word(0x1528288);b!=priorCore;b=Word(b+16)) Call(Slot(b,0),{0,b},{w});
        for (U b=Word(0x1528298);b!=0x18ecdac;b=Word(b+16)) Call(Slot(b,0),{0,b},{w});
        Run("assert(GetCameraPositionAndZoom==nil and GetCameraRotationAngle==nil)");
        for (U b=Word(0x152933c);b!=priorSim;b=Word(b+16)) Call(Slot(b,0),{0,b},{w});
        Call(0x500cb0,{0,0,0,0,w},{0x1577eac,P(methods)});
        Call(0xecf870,{},{L,P("methods")});
        Call(0x4267e0,{0,P(methods)});
        Call(0x4709a0,{},{L,U(-10002)});
        Call(0x41f710,{0,P(methods)});
        Check(!state.Top());
        Word(c)=0x1393e24;
        Word(c+4)=Word(c+8)=c+4;
        Word(c+0x5e4)=P(map);
        Word(c+0xc24)=Word(c+0xc2c)=P(head);Word(c+0xc30)=~0u;
        Word(c+0xc40)=Word(c+0xc44)=P(clock);clock[1]=Bits(t.Time());
        Word(0x18ca63c)=P(session);session[0x408/4]=P(&owner);
        Flag(0x18ca540,t.Controller());Flag(0x1526942,t.SpinPitch());
        Check(Call(0x9c40a0,{w})==1 && state.Top()==1);
        Check(Word(Word(L+0x20)-4)==Bits(t.Controller()?36:18));
        Check(!Call(0x9c5ab0,{0,w}));
        Check(Word(0x1526a40)==Bits(t.Controller()?36:18));
        Call(0x426690,{},{L,1});
        Word(0x1526a40)=Bits(2.5f);
        camera32::Point2 pos{4,6},size{t.Width(),480};
        Call(0x9b9c50,{0,c},{P(&pos),P(&size)});
        Word(c+0xb58)=Word(c+0xb5c)=Bits(t.Lens());
        Word(c+0xb60)=Bits(t.Pitch());Word(c+0xb68)=Bits(t.Yaw());
        Word(c+0xb70)=Bits(t.Distance());Word(c+0xb74)=Bits(90);
        Call(0x406b10,{},{event,1});
    }
    ~Original() {
        Word(0x18ca63c)=0;
        eye->~Camera();secondary->~Camera();
    }
    void Run(const std::string& source) {
        if (state.Run(source.c_str())) {
            std::fprintf(stderr,"%s\n",reinterpret_cast<char*>(Call(0x41b060,{},{state.Get(),U(-1)})));
            Check(false);
        }
        Check(!state.Top());
    }
    void Record() {
        for (auto* name:results) {
            Call(0x46f8c0,{},{state.Get(),P(name)});
            U slot=Word(state.Get()+0x20)-8;
            Check(Word(slot)==3);
            Print(Word(slot+4));
            Call(0x426690,{},{state.Get(),1});
        }
        for (U p:{0xb58,0xb5c,0xb60,0xb64,0xb68,0xb6c,0xb70,0xb74,0xb78,0xba8,0xbac}) Print(Word(c+p));
        Print(Word(0x1526a40));
        for (U p:{0xb94,0xbb4}) {
            gpg::Vector3 v;
            std::memcpy(&v,raw+p/4,sizeof v);Print(v);
        }
        for (U p:{0xbb0,0xc3c,0xcdc}) Print(Word(c+p));
        for (U p:{0xb55,0xb56,0xb8c,0xc01,0xc4c,0x10e5,0x10e6,16}) Print(Word(c+p)&255);
        gpg::Vector3 v;
        std::memcpy(&v,raw+0xc54/4,sizeof v);Print(v);
        for (U p:{0xc60,0xc70,0xc74,0xc78,0xc64,0xc68,0xc6c}) Print(Word(c+p));
        std::puts("");
    }
    void Projection() {
        // Compare the desktop projection without polling a physical controller.
        Flag(0x18ca540,false);
        for (bool use:{true,false}) {
            cinematic=use;
            Call(0x9bfb70,{},{c});
            Print(eye->matrices.projection);
        }
    }
};
} // namespace cammethods

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    for (unsigned f:{0x10671e0,0x10647a0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220,0x1088210,0x10881f0}) Call(f);
    HookJump(0x9baab0,reinterpret_cast<void*>(&cammethods::NIS));
    bvser32::Word(0x18ca540)=0;
    bvser32::Word(0x18ca54c)=0;
    script32::Runtime runtime;
    cammethods::Setup();
    int rc=cammethods::Cases<cammethods::Original>(argc,argv);
    camerascript32::Finish();
    FreeLibrary(dll);
    return rc;
}

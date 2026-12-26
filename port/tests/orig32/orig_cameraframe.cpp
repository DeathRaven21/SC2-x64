#include "camera.h"
#include "height_map.h"
#include "bvser.h"
#include "../cameraframe_fixture.h"
#include <windows.h>
#include <new>

namespace camframe {
using namespace camera32;
using bvser32::Word;
using U=unsigned;
static bool cinematic;
static int __stdcall NIS(U) { return cinematic; }

void Check(const Trial& t,terrain32::Map& terrain) {
    alignas(16) U raw[0x1100/4]{},session[0x500/4]{},army[0x200/4]{},owner=P(army);
    U map[0x1578/4]{P(&terrain),0,12,10,116,106};
    map[0x1534/4]=t.wet;
    map[0x1538/4]=Bits(1.25f);
    U c=P(raw);
    auto& secondary=*new(raw+0x60/4) Camera;
    auto& eye=*new(raw+0x5e8/4) Camera;
    Word(c)=0x1393e24;
    Word(c+0x5e4)=P(map);
    Word(c+0xbb0)=t.mode;
    Word(0x18ca63c)=P(session);
    session[0x408/4]=P(&owner);
    army[0x18c/4]=t.defeated;
    auto flag=[](U address,bool value) { *reinterpret_cast<unsigned char*>(address)=value; };
    flag(0x1526942,t.spinPitch);
    flag(0x1526943,t.cursor);
    flag(c+0x10e5,t.lockFocus);
    flag(c+0x10e6,t.lockFov);
    flag(c+0xb55,t.rotate);
    flag(c+0xb56,t.reset);
    Word(0x15269d4)=Bits(t.farZoom);
    Word(0x15269d8)=Bits(t.nearFov);
    Word(0x15269dc)=Bits(t.farFov);
    cinematic=t.cinematic;
    Point2 pos{4,6},size{t.width,t.height},pointer{t.x,t.y};
    Call(0x9b9c50,{0,c},{P(&pos),P(&size)});
    Call(0x9bd2c0,{0,c},{P(&pointer)});
    eye.SetFPS(t.width/t.height);
    eye.SetLookAt({71,43,89},{64,0,64},{0,1,0});
    Word(c+0xb58)=Bits(1.f);
    Word(c+0xb60)=Bits(t.pitch);
    Word(c+0xb64)=Bits(.85f);
    Word(c+0xb68)=Bits(t.yaw);
    Word(c+0xb6c)=Bits(2.75f);
    Word(c+0xb70)=Bits(t.range);
    Word(c+0xb74)=Bits(t.target);
    std::memcpy(raw+0xbb4/4,&t.goal,sizeof(t.goal));
    if (t.sample>=0) {
        flag(0x18cad41,t.Free());
        flag(0x18ca540,t.Controller());
        flag(0x18ca546,t.Slow());
        Word(0x1526a24)=Bits(t.Rate());
        Call(0x9bb190,{0,c},{U(t.MouseMode())});
        Call(0x9ba0c0,{0,c},{Bits(t.Scale())});
        Word(0x1526a20)=Bits(t.Near());
        flag(c+0xb8c,t.Dead());
        flag(c+0xc01,t.Drift());
        flag(c+0xc00,t.Scrolled());
        auto focus=t.PreviousFocus(),goal=t.PreviousGoal();
        std::memcpy(raw+0xbd8/4,&focus,sizeof focus);
        std::memcpy(raw+0xbe4/4,&goal,sizeof goal);
        Word(c+0xbfc)=Bits(1.f);
        Word(c+0xc04)=Bits(62500.f);
        Word(c+0x10d8)=Bits(.375f);
        Word(c+0x10dc)=Bits(t.Threshold());
        Word(c+0x10e0)=Bits(.1f);
        for (int frame=0;frame<3;++frame) {
            if (t.singleZoom) {
                unsigned short saved;
                __asm__ volatile("fnstcw %0":"=m"(saved));
                const unsigned short control=saved&~0x300;
                __asm__ volatile("fldcw %0"::"m"(control));
                Call(0x9bec00,{},{c,Bits(.25f),Bits(t.dt)});
                __asm__ volatile("fldcw %0"::"m"(saved));
                Print(Word(c+0xb70));
                continue;
            }
            Call(0x9bec00,{},{c,Bits(.25f),Bits(t.dt)});
            for (U offset:{0xb70,0xb74,0xb58,0xb60,0xb68}) Print(Word(c+offset));
            for (U offset:{0xbb4,0xb94,0xbd8,0xbe4}) Print(*reinterpret_cast<Vector3*>(c+offset));
            Print(Word(c+0x10d8));Print(Word(c+0xbfc));Print(Word(c+0xc00)&255);
        }
        flag(0x18cad41,false);flag(0x18ca540,false);flag(0x18ca546,false);
        Word(0x1526a20)=Bits(36.f);Word(0x1526a24)=Bits(1.f);
        eye.~Camera();secondary.~Camera();Word(0x18ca63c)=0;
        return;
    }
    for (int frame=0;frame<3;++frame) {
        Call(0x9bec00,{},{c,Bits(.25f),Bits(t.dt)});
        Call(0x9bfb70,{},{c});
        Print(Word(c+0xb70));Print(Word(c+0xb58));Print(Word(c+0xb60));Print(Word(c+0xb68));
        Print(Word(c+0xb54));
        Print(*reinterpret_cast<Vector3*>(c+0xbb4));
        Print(*reinterpret_cast<Vector3*>(Call(0x9ba550,{0,c})));
        Print(float(CallF(0x9ba560,{0,c})));
        Print(eye.pose);Print(eye.matrices.projection);Print(eye.matrices.viewProjection);
    }
    for (unsigned i=0;i<4;++i) {
        flag(0x18ca540,i&1);
        flag(0x18ca54c,i&2);
        std::memcpy(raw+0xbb4/4,&t.goal,sizeof(t.goal));
        Call(0x9be6c0,{0,0,0,0,c});
        Print(*reinterpret_cast<Vector3*>(c+0xbb4));
    }
    flag(0x18ca540,false);
    flag(0x18ca54c,false);
    eye.~Camera();
    secondary.~Camera();
    Word(0x18ca63c)=0;
}
} // namespace camframe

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
    for (unsigned f:{0x10671e0,0x10647a0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x10980f0,0x1098220,0x1088210,0x10881f0}) Call(f);
    HookJump(0x9baab0,reinterpret_cast<void*>(&camframe::NIS));
    bvser32::Word(0x18ca540)=0;
    bvser32::Word(0x18ca54c)=0;
    int rc=camframe::Run<terrain32::Map>(argc,argv,camframe::Check);
    FreeLibrary(dll);
    return rc;
}

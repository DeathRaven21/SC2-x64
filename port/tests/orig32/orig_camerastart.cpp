#include "camera_focus.h"
#include "../camerastart_fixture.h"

namespace camfocus {
static int __stdcall Cinematic(U) { return 0; }
struct Initial : Driver {
    U vtable[10]{},settings=P(vtable);
    static int __thiscall Preference(U*,U,int fallback) { return fallback; }
    Initial(const InitialView& t,terrain32::Map& heights) : Driver(t.TrialData(),heights) {
        vtable[4]=vtable[9]=P(reinterpret_cast<void*>(Preference));
        Word(0x18f1c90)=P(&settings);
    }
    ~Initial() { Word(0x18f1c90)=0; }
    void Check(const InitialView& t) {
        map[2]=t.partial?12:0;map[3]=t.partial?10:0;
        map[4]=t.size-(t.partial?28:0);map[5]=t.size-(t.partial?36:0);
        map[0x1534/4]=U(t.wet);map[0x1538/4]=Bits(5.f);
        Word(0x15269d0)=Bits(18);Word(0x15269d4)=Bits(-1);
        Word(0x15269d8)=Word(0x15269dc)=Bits(60);
        Word(0x15269e0)=Bits(30);Word(0x15269e4)=Bits(70);
        Word(0x1526a14)=Bits(1.1f);
        Flag(c+0x10ec,true);
        Point2 origin{t.x,t.y},size{t.width,t.height};
        Call(0x9b9c50,{0,c},{P(&origin),P(&size)});
        Call(0x9bce90,{0,c});
        if (t.range>0) {
            float h=t.range*.5f;
            Vector3 pad{h,20,h};
            FocusBounds({t.focus-pad,t.focus+pad},2);
            Stop();
            clock[1]=Bits(t.Time()+2);
            Call(0x9bf350,{},{c,Bits(1)});
        }
        Call(0x9bfb70,{},{c});
        Print(Word(c+0xb70));Print(Word(c+0xb58));Print(Word(c+0xb60));Print(Word(c+0xb68));
        Vector(c+0xb94);Vector(c+0xbb4);Print(float(CallF(0x9ba560,{0,c})));
        Print(eye->pose);Print(eye->origin);Print(eye->size);
        Print(eye->matrices.projection);Print(eye->matrices.viewProjection);
        Print(eye->Project(t.focus));
    }
};
} // namespace camfocus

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
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0x9baab0,reinterpret_cast<void*>(&camfocus::Cinematic));
    bvser32::Word(0x18ca540)=0;
    bvser32::Word(0x18ca54c)=0;
    int rc=camfocus::Start<terrain32::Map>(argc,argv,[](const auto& t,auto& map) {
        camfocus::Initial d(t,map);
        d.Check(t);
    });
    FreeLibrary(dll);
    return rc;
}

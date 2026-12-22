#include "camera_script.h"
#include "camera.h"
#include "../camnis_fixture.h"
#include <windows.h>
#include <new>

namespace camnis {
using bvser32::Word;
using floats::Bits;
struct Original : camerascript32::Camera {
    camera32::Camera* secondary=new(raw+0x60/4) camera32::Camera;
    camera32::Camera* eye=new(raw+0x5e8/4) camera32::Camera;
    U timeFn=P(reinterpret_cast<void*>(Time)),clock=P(&timeFn);
    static float __thiscall Time(U*) { return 0; }
    Original() : Camera("WorldCamera") {
        Word(c)=0x1393e24;
        Word(c+4)=Word(c+8)=c+4;
        Word(c+0xc40)=Word(c+0xc44)=P(&clock);
        Word(c+0x10e4)=0x00010100;
        Word(c+0xcd4)=Bits(1);
        camera32::Point2 origin{},size{800,600};
        Call(0x9b9c50,{0,c},{P(&origin),P(&size)});
        Word(c+0xb68)=Bits(.75f);
        Word(c+0xb60)=Bits(.25f);
    }
    ~Original() {
        eye->~Camera();
        secondary->~Camera();
    }
    void Run(const std::string& code) { Check(!state.Run(code.c_str()) && !state.Top()); }
    void Test(float range,float fov) {
        Word(c+0xb70)=Bits(range);
        Word(c+0xb58)=Bits(fov);
        Print(Call(0x9baab0,{},{c})&255);
        Call(0x9bfb70,{},{c});
        Print(eye->matrices.projection);
        Call(0x9c1560,{},{Bits(.5f),Bits(.125f)});
        Print(eye->matrices.projection);
    }
};
} // namespace camnis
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
    bvser32::Word(0x18ca540)=bvser32::Word(0x18ca54c)=0;
    script32::Runtime runtime;
    camerascript32::Setup();
    camnis::Cases<camnis::Original>(argc,argv);
    camerascript32::Finish();
    FreeLibrary(dll);
    return 0;
}
#pragma once
#include "maui_text.h"
#include "camera.h"
#include "../econ_label_font.h"
#include <new>

namespace mauitest {
static U state;
static U __cdecl VM() { return state; }
static bool __thiscall Frames(U* self) { return self[2]!=self[3]; }
inline void MockFont() {
    using namespace econfont;
    SetImport(0x10c51e0,reinterpret_cast<void*>(Font));
    SetImport(0x10c51e4,reinterpret_cast<void*>(Context));
    SetImport(0x10c51e8,reinterpret_cast<void*>(Bitmap));
    SetImport(0x10c51ec,reinterpret_cast<void*>(Select));
    SetImport(0x10c51f0,reinterpret_cast<void*>(Metrics));
    SetImport(0x10c51f4,reinterpret_cast<void*>(Kerning));
    SetImport(0x10c51f8,reinterpret_cast<void*>(Discard));
    SetImport(0x10c51fc,reinterpret_cast<void*>(Align));
    SetImport(0x10c5200,reinterpret_cast<void*>(Stock));
    SetImport(0x10c5204,reinterpret_cast<void*>(Color));
    SetImport(0x10c5208,reinterpret_cast<void*>(Color));
    SetImport(0x10c520c,reinterpret_cast<void*>(Pixel));
    SetImport(0x10c58e4,reinterpret_cast<void*>(Fill));
    SetImport(0x10c58e8,reinterpret_cast<void*>(Draw));
}
inline void PrepareFloatText() {
    PrepareText();
    Call(0x1086470);
    Call(0xb661b0);
    U type=bvser32::Lookup(0x156a048);
    Check(type==0x18eb568 && Word(type+8)==0x1e4);
    Check(!std::strcmp(reinterpret_cast<char*>(Call(0x998110)),"CMauiFloatText"));
    U local[20]{};
    Check(Call(0x998120,{0,P(local)},{0})==P(local) && local[0]==0x131f4a4);
    local[0]=0;
    Call(0x998180,{0,0,0,0,P(local)});
    Check(local[0]==0x131f4a4);
    Check(Call(0x998030)==type && Call(0x9993a0)==type);
    Call(0x1086510);
    Call(0x1086490);
    Call(0x10864b0);
    for (U fn=0x10864d0;fn<=0x1086500;fn+=16) Call(fn);
    Call(0x1086550);
    Check(Word(0x18eb564)==0x7fc00000);
}
template<class Body> int WithCamera(Body run) {
    PrepareFloatText();
    MockFont();
    HookJump(0xac1100,reinterpret_cast<void*>(VM));
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto multiply=dll?GetProcAddress(dll,"D3DXMatrixMultiply"):nullptr;
    auto inverse=dll?GetProcAddress(dll,"D3DXMatrixInverse"):nullptr;
    if (!multiply || !inverse) return 3;
    SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
    SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
    camera32::Camera::defaultLOD=1;
    camera32::Camera::fpsFov=75;
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    alignas(16) U raw[0x1100/4]{};
    U c=P(raw);
    auto& secondary=*new(raw+0x60/4) camera32::Camera;
    auto& eye=*new(raw+0x5e8/4) camera32::Camera;
    Word(c)=0x1393e24;
    std::strcpy(reinterpret_cast<char*>(c+0x5cc),"WorldCamera");
    Word(c+0x5dc)=11;
    Word(c+0x5e0)=15;
    camera32::Point2 pos{2,6},size{900,540};
    Call(0x9b9c50,{0,c},{P(&pos),P(&size)});
    eye.SetOrthographic(160,90,1,512);
    eye.SetLookAt({71,43,89},{64,0,64},{0,1,0});
    U registry=Call(0x9c12a0);
    Word(registry+4)=P(&c);
    Word(registry+8)=Word(registry+12)=P(&c+1);
    int result=run();
    Word(registry+4)=Word(registry+8)=Word(registry+12)=0;
    eye.~Camera();
    secondary.~Camera();
    FreeLibrary(dll);
    Check(Call(0x999580)==0x1577e3c);
    Call(0x10b9600);
    FinishText();
    return result;
}
} // namespace mauitest

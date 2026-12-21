#include "camera_focus.h"
#include "../cameramotion_fixture.h"

namespace camfocus {
struct Motion : Driver {
    Motion(const Trial& t,terrain32::Map& map) : Driver(t,map) {
        Word(c+0xcdc)=t.n%3;
        for (U j=0;j<4;++j) {
            auto prev=t.Unit(j)-delta;
            std::memcpy(units[j]+0x9c/4,&prev,sizeof prev);
            for (int offset:{0x70,0x8c,0xa8}) units[j][offset/4]=Bits(1.f);
        }
    }
    void Frame(float time,float fraction,float elapsed) {
        clock[1]=Bits(time);
        Call(0x9be3c0,{},{c,Bits(fraction),Bits(elapsed)});
        Call(0x9bf350,{},{c,Bits(fraction)});
        Report();
        Print(Word(c+0xc34));Print(Word(c+0xc38)&255);Print((Word(c+0xb54)>>16)&255);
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
    bvser32::Word(0x18ca540)=0;
    bvser32::Word(0x18ca54c)=0;
    int rc=camfocus::Run<terrain32::Map>(argc,argv,[](const auto& t,auto& map) {
        camfocus::Motion d(t,map);
        camfocus::Frames(d,t);
    });
    FreeLibrary(dll);
    return rc;
}

#include "camera_focus.h"
#include "../cameraevents_fixture.h"

namespace camfocus {
struct Events : Driver {
    U root[6]{},node[6]{};
    Events(const Trial& t,terrain32::Map& heights) : Driver(t,heights) {
        session[0x60/4]=P(root);
        root[0]=root[1]=root[2]=P(node);
        root[5]=0x101;
        node[0]=node[1]=node[2]=P(root);
        node[3]=103;
        node[4]=P(units[3]);
        node[5]=1;
    }
    void Enable(bool enabled) { Call(0x9bb0f0,{0,c},{U(enabled)}); }
    void Apply(const Shake (&shakes)[3],const Shot (&events)[4],bool active) {
        for (const auto& event:shakes) Call(0x9bb100,{0,c},{P(&event)});
        Word(0x18ca63c)=active ? P(session) : 0;
        for (const auto& event:events) Call(0x9bb1a0,{0,c},{P(&event)});
        Word(0x18ca63c)=P(session);
    }
    void Advance(float seconds) {
        Call(0x9be3c0,{},{c,Bits(1),Bits(seconds)});
        Show();
    }
    void Show() {
        Report();
        Print(Word(c+0xc34));Print(Word(c+0xc38)&255);
        for (U offset=0xcb4;offset<=0xccc;offset+=4) Print(Word(c+offset));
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
        camfocus::Events d(t,map);
        camfocus::Handoff(d,t);
    });
    FreeLibrary(dll);
    return rc;
}

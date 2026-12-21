#include "camera_focus.h"
#include "../camerafollow_fixture.h"

namespace camfocus {
struct Follow : Driver {
    U visuals[4][0xe4/4]{},poses[4][0x84/4]{},bones[4][100/4]{};
    Follow(const Trial& t,terrain32::Map& map) : Driver(t,map) {
        Word(c+0xcdc)=(t.n/7)%3;
        // Hold range and movement input fixed after completion to isolate
        // the normal frame's logical heading from the tracked bone's heading.
        Flag(c+0x10e5,true);
        for (U i=0;i<4;++i) {
            auto current=Logical(t,i);
            auto previous=current;
            previous.position=current.position+previousOffset;
            std::memcpy(units[i]+0x70/4,&current,sizeof current);
            std::memcpy(units[i]+0x8c/4,&previous,sizeof previous);
            std::memcpy(units[i]+0x184/4,&current,sizeof current);
            units[i][0xa8/4]=Bits(1.f);
            if (t.n%11==0) continue;
            auto root=Skeleton(t,i,true),bone=Skeleton(t,i,false);
            std::memcpy(poses[i]+3,&root,sizeof root);
            std::memcpy(bones[i],&bone,sizeof bone);
            poses[i][0x34/4]=P(bones[i]);
            poses[i][0x80/4]=1;
            visuals[i][0xe0/4]=P(poses[i]);
            units[i][0x24/4]=P(resource);
            units[i][0x2c/4]=P(visuals[i]);
        }
    }
    void Subjects(U mask,const Trial& t,int bone,float duration,float turn) {
        U selected[3]{};
        Call(0x9c5d40,{0,0,0,0,P(selected)});
        for (U i=0;i<4;++i) if (mask&(1u<<i)) {
            U out[3]{};
            Call(0x9c5d70,{0,0,0,0,P(out)},{P(selected),P(units[i])});
        }
        Call(0x9bdb90,{},{c,P(selected),Bits(t.tilt),Bits(t.distance),Bits(duration),Bits(turn),U(bone)});
        Call(0x9c2560,{P(selected)});
    }
    void Frame(float time,float fraction,float elapsed) {
        clock[1]=Bits(time);
        Call(0x9be3c0,{},{c,Bits(fraction),Bits(elapsed)});
        if (Word(c+0xc64)) Call(0x9bf350,{},{c,Bits(fraction)});
        else Call(0x9bec00,{},{c,Bits(fraction),Bits(elapsed)});
        Report();
        Print(Word(c+0xc30));Print(Word(c+0xc50));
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
        camfocus::Follow d(t,map);
        camfocus::Track(d,t);
    });
    FreeLibrary(dll);
    return rc;
}

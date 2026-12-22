#include "camera_focus.h"
#include "engine_stats.h"
#include "../cameracoords_fixture.h"

namespace camfocus {
struct Coordinates32 : Driver {
    using Driver::Driver;
    void Start(const Trial& t) {
        map[0x1548/4]=Bits(t.point.y);
        Call(0x9b9be0,{0,c},{t.controller});
        Print(Call(0x9b9bf0,{0,c})&255);
        std::printf("%s ",reinterpret_cast<char*>(Call(0x9b9bb0,{0,c})));
        const char* name="test-world-camera-with-a-long-name";
        Word(c+0x5cc)=P(name);
        Word(c+0x5dc)=Word(c+0x5e0)=U(std::strlen(name));
        std::printf("%s ",reinterpret_cast<char*>(Call(0x9b9bb0,{0,c})));
        eye->SetFPS(4.f/3.f);
        eye->SetLookAt({71,43,89},{64,0,64},{0,1,0});
        std::memcpy(raw+0xb94/4,&t.point,12);
        if (t.n%19==0) Word(c+0xb60)=Bits(0);
        const auto goal=t.point+Vector3{2,3,4};
        std::memcpy(raw+0xbb4/4,&goal,12);
    }
    void Mode(const char* name) {
        stats32::Text s{};
        s.size=U(std::strlen(name));
        s.capacity=s.size<16?15:s.size;
        if (s.size<16) std::memcpy(s.small,name,s.size+1);
        else s.heap=const_cast<char*>(name);
        Call(0x9baa20,{0,0,0,0,0,P(&s)},{c});
        Print(Word(c+0xcdc));
    }
    void Hit(float x,float y,bool elevated) {
        Point2 pos{x,y};
        Vector3 result;
        Call(0x9b9e10,{0,c},{P(&result),P(&pos),elevated});
        Print(result);
    }
    void Absolute(bool value) {
        Call(0x9ba0f0,{},{c,value});
        Print(Call(0x9ba480,{c})&255);
        Vector(c+0xb94);Print(Word(c+0xb70));Print(Word(c+0xb74));
    }
    void Target() {
        Vector3 point;
        Box box;
        Call(0x9bb3d0,{0,c},{P(&point)});
        Call(0x9bb400,{0,c},{P(&box)});
        Print(point);Print(box);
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
        camfocus::Coordinates32 d(t,map);
        camfocus::Coordinates(d,t);
    });
    FreeLibrary(dll);
    return rc;
}

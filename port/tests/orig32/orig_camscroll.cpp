#include "camera_script.h"
#include "camera.h"
#include "../camscroll_fixture.h"
#include <windows.h>
#include <new>

namespace camscroll {
inline int x,y;
inline void Move(int a,int b) { x=a;y=b; }
using bvser32::Word;
using floats::Bits;
struct Original : camerascript32::Camera {
    camera32::Camera* secondary=new(raw+0x60/4) camera32::Camera;
    camera32::Camera* eye=new(raw+0x5e8/4) camera32::Camera;
    U grid[3]{0,257,257},map[6]{P(grid),0,12,10,228,220};
    U session[0x600/4]{},army[0x200/4]{},owner=P(army);
    U functions[2]{0,P(reinterpret_cast<void*>(Cursor))},handler[2]{P(functions)};
    static void __thiscall Cursor(U*,int a,int b) { Move(a,b); }
    Original() : Camera("WorldCamera") {
        Word(c)=0x1393e24;
        Word(c+4)=Word(c+8)=c+4;
        Word(c+0x5e4)=P(map);
        session[0x408/4]=P(&owner);
        session[0x528/4]=Bits(-103.625f);
        session[0x52c/4]=Bits(79.999f);
        Check(!state.Run("function import() return {IsNISMode=function() return nis end} end"));
    }
    ~Original() {
        Word(0x18ca540)=Word(0x18ca63c)=Word(0x18eae34)=0;
        eye->~Camera();secondary->~Camera();
    }
    void Test(const Trial& t) {
        Check(!state.Run(t.NIS()?"nis=true":"nis=false"));
        x=y=-1;
        Word(0x18ca63c)=t.Session()?P(session):0;
        Word(0x18eae34)=t.Feedback()?P(handler+1):0;
        Word(0x18ca540)=t.Controller();
        Word(0x15269fc)=Bits(t.pan);Word(0x1526a00)=Bits(t.key);Word(0x1526a04)=Bits(t.joy);
        for (int i=0;i<3;++i) Word(0x1526a28+4*i)=Bits(t.rates[i]);
        camera32::Point2 origin{},size{t.width,t.height};
        Call(0x9b9c50,{0,c},{P(&origin),P(&size)});
        std::memcpy(eye->inverseView.row[0],&t.side,12);
        std::memcpy(eye->inverseView.row[1],&t.forward,12);
        Word(c+0xb70)=Bits(t.distance);
        Word(c+0xbb0)=t.n%5;
        Word(c+0xc34)=Bits(.25f);
        Word(c+0xc38)=1;
        Word(c+0xc00)=0;
        Word(c+0x10e4)=0;
        std::memcpy(raw+0xbb4/4,&t.goal,12);
        auto method=[&](U offset) { return bvser32::Slot(c,offset/4); };
        Call(method(0xd8),{0,c},{Bits(t.strength)});
        Call(method(0xcc),{0,c},{Bits(t.scale)});
        Call(method(0xc0),{0,c},{U(t.MouseMode())});
        Print(Call(method(0xc4),{0,c})&255);
        Print(Word(c+0x58));
        Print(Call(method(0xd4),{0,c})&255);
        Call(method(0xd0),{0,c});
        Print(Call(method(0xd4),{0,c})&255);
        camera32::Point2 delta{t.x,t.y};
        Call(method(0x90),{0,c},{P(&delta),U(t.Keyboard())});
        for (U offset:{0xbb4,0xbb8,0xbbc,0xbb0,0xc34}) Print(Word(c+offset));
        Print(Word(c+0xc38)&255);Print(Word(c+0xc00)&255);
        Print(x);Print(y);
        Check(!state.Top());
    }
};
} // namespace camscroll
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
    camscroll::Cases<camscroll::Original>(argc,argv);
    camerascript32::Finish();
    FreeLibrary(dll);
    return 0;
}
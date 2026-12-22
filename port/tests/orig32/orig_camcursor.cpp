#include "camera_focus.h"
#include "../camcursor_fixture.h"

namespace camfocus {
void Sample(const Trial& t,terrain32::Map& heights) {
    Driver d(t,heights);
    U c=d.c,session=P(d.session),cursor=session+0x50c;
    CursorCase sample{t};
    Word(cursor)=bool(t.n&2);
    Word(cursor+0x1c)=Bits(-91.f);
    Word(cursor+0x20)=Bits(77.f);
    auto position=sample.Cursor();
    std::memcpy(reinterpret_cast<void*>(cursor+4),&position,12);
    Word(cursor+0x18)=t.n;
    U head=P(d.units[0])+8;
    if (t.n&1) { Word(cursor+0x10)=head;Word(head)=cursor+0x10; }
    Word(0x18ca63c)=sample.Active()?session:0;
    if (sample.Alternate()) std::memcpy(reinterpret_cast<void*>(c+0x5cc),"worldcamera",12);
    d.Flag(0x18ca540,false);
    d.Flag(P(d.army)+0x18c,sample.Defeated());
    d.Flag(0x1526a1c,sample.Fixed());
    Word(c+0xb70)=Bits(sample.Distance());
    for (U offset:{0xb94,0xbb4}) std::memcpy(reinterpret_cast<void*>(c+offset),&t.point,12);
    Point2 pointer{sample.X(),sample.Y()};
    Call(0x9bd2c0,{0,c},{P(&pointer)});
    auto& other=*d.secondary;
    other.SetViewport({2,3},{900,530});
    other.SetFPS(900.f/530);
    other.SetLookAt(sample.Eye(),sample.Target(),{0,1,0});
    auto snap=[&](Vector3 v) {
        Call(0x9c0830,{},{c,P(&v),P(&other)});
        Print(v);
    };
    snap(t.Unit(1));
    Call(0x9c06a0,{},{c});
    for (U p:{c+0xb94,c+0xbb4,cursor+4}) Print(*reinterpret_cast<Vector3*>(p));
    for (U offset:{0x1c,0x20,0,0x18}) Print(Word(cursor+offset));
    snap(t.Unit(2));
    Print(U(Word(cursor+0x10)!=0));
    if ((t.n&1) && (Word(cursor+0x10)!=head || Word(head)!=cursor+0x10 || Word(cursor+0x14)))
        std::abort();
}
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
    int rc=camfocus::Run<terrain32::Map>(argc,argv,camfocus::Sample);
    FreeLibrary(dll);
    return rc;
}

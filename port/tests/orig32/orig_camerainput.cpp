#include "camera.h"
#include "bvser.h"
#include "../camerainput_fixture.h"
#include <windows.h>
#include <new>

namespace caminput {
using namespace camera32;
using bvser32::Word;
using U=unsigned;

void Check(const Trial& t) {
    alignas(16) U raw[0x1100/4]{},session[0x500/4]{},army[0x200/4]{},owner=P(army);
    U grid[]{0,U(t.w+1),U(t.h+1)};
    U map[]{P(grid),0,12,8,U(t.w-28),U(t.h-60)};
    U c=P(raw);
    auto& secondary=*new(raw+0x60/4) Camera;
    auto& eye=*new(raw+0x5e8/4) Camera;
    Word(c)=0x1393e24;
    Word(c+0x5e4)=P(map);
    Word(c+0xbb0)=t.mode;
    Word(0x18ca63c)=P(session);
    session[0x408/4]=P(&owner);
    army[0x18c/4]=t.defeated;
    *reinterpret_cast<unsigned char*>(0x18ca540)=t.controller;
    *reinterpret_cast<unsigned char*>(0x1526942)=t.changePitch;
    Word(0x15269d4)=Bits(t.limit);
    Call(0x9bb960,{0,c},{t.expanded});
    Point2 pos{2,6},size{t.width,t.height};
    Call(0x9b9c50,{0,c},{P(&pos),P(&size)});
    pos=size={};
    Call(0x9b9ce0,{0,c},{P(&pos),P(&size)});
    auto pointer=[&]{ Point2 a{};std::memcpy(&a,raw+0xba0/4,8);Print(a); };
    Print(pos);Print(size);pointer();
    Print(secondary.origin);Print(secondary.size);
    if (t.fps) eye.SetFPS(t.width/t.height);
    else eye.SetOrthographic(160,90,1,512);
    eye.SetLookAt({71,43,89},{64,0,64},{0,1,0});
    Call(0x9bb2b0,{0,c},{Bits(t.lod)});
    Print(secondary.lod);Print(eye.lod);Print(eye.pixel);
    Point2 delta{t.dx,t.dy};
    Call(0x9bd2c0,{0,c},{P(&delta)});
    pointer();
    Call(0x9bb940,{0,c},{Bits(t.dx)});
    Print(Word(c+0x10e8));
    Word(c+0xb70)=Bits(82);
    Print(float(CallF(0x9ba570,{0,c})));
    Print(float(CallF(0x9bb2e0,{0,c},{0,0})));Print(float(CallF(0x9bb2e0,{0,c},{0,1})));
    Print(float(CallF(0x9bb2e0,{0,c},{1,0})));Print(float(CallF(0x9bb3c0,{0,c})));
    Call(0x9ba590,{0,c},{Bits(t.zoom)});
    for (float z:{t.steps,-t.steps}) {
        Call(0x9bd2e0,{0,c},{Bits(z)});
        Regs regs{c};
        call_orig(0x9ba580,&regs,nullptr,0);
        Print(regs.xmm0);Print(Word(c+0xb78));
    }
    auto state=[&] { Print(Call(0x9ba9e0,{0,c})&255);Print((Word(c+0xb54)>>16)&255); };
    Call(0x9ba9f0,{0,c});
    state();Print(Word(c+0xbb0));
    Call(0x9ba9a0,{0,c},{Bits(t.pitch)});
    Call(0x9ba9c0,{0,c},{Bits(t.yaw)});
    Call(0x9ba880,{0,c},{P(&delta)});
    Print(float(CallF(0x9ba5c0,{0,c})));Print(float(CallF(0x9ba5b0,{0,c})));
    state();
    Call(0x9ba9f0,{0,c});
    state();Print(Word(c+0xbb0));
    Call(0x9ba990,{c});
    state();
    Call(0x9ba5d0,{0,c},{Bits(t.steps)});
    Print(eye.pose);
    Call(0x9ba650,{0,c},{P(&delta)});
    Print(eye.pose);
    delta.x*=.1f;delta.y*=.1f;
    Call(0x9ba750,{0,c},{P(&delta)});
    Print(eye.pose);Print(eye.matrices.viewProjection);
    Vector3 v{75,16,80};
    Print(CallF(0x9bb280,{0,c},{P(&v)}));
    Point2 p{};
    Call(0x9ba0a0,{0,c},{P(&p),P(&v)});
    Ray ray{};
    Call(0x9b9dc0,{0,c},{P(&ray),P(&p)});
    Print(p);Print(ray);
    eye.~Camera();
    secondary.~Camera();
    Word(0x18ca63c)=0;
}
} // namespace caminput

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
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    int rc=caminput::Run(argc,argv,caminput::Check);
    FreeLibrary(dll);
    return rc;
}

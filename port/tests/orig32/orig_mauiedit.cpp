#include "maui_edit.h"
#include "../mauiedit_fixture.h"
#include <cstdarg>

namespace mauitest {
using namespace maui32;
static void __cdecl Log(const char* fmt,...) {
    if (!dump) return;
    std::va_list args;
    va_start(args,fmt);
    std::vprintf(fmt,args);
    std::putchar('\n');
    va_end(args);
}
struct Original : Edit {
    void Style(U i) {
        U p=Self();
        Check(Flag(0xeb) && Field(0x13c)==~0u && Field(0x144)==0xff000000u);
        Call(0x98e8c0,{p,i&1});
        Call(0x98e920,{p,i+1});
        Call(0x98e940,{p,0});
        Check(!(Call(0x98e950,{p})&255));
        Call(0x98e960,{p,i+2});
        Call(0x98e980,{p,i+3});
        Call(0x98e9a0,{p,i+4});
        Call(0x98ea00,{p,i&1});
        Call(0x98ea20,{0xf0112233,p});
        Check(Flag(0x150)==(i&1) && (Call(0x98e950,{p})&255));
        Check(Call(0x98e930,{p})==i+1 && Call(0x98e970,{p})==i+2);
        Check(Call(0x98e990,{p})==i+3 && Call(0x98e9b0,{p})==i+4);
        Check(Call(0x98ea30,{p})==0x112233);
        float seconds=(i%13)*.125f;
        Regs r{p};
        r.xmm0=Bits(seconds);
        Call(0x990ff0,r,{(i*13)&255,(i*37)&255});
        for (U j=0;j<5;++j) {
            Call(0x98f3d0,{0,p},{Bits(.125f+j*.035f)});
            std::printf("alpha %x\n",Field(0x17c));
        }
        dump=true;
        Call(0x98ee50,{0,p});
        dump=false;
    }
    void Focus(U i) {
        U p=Self();
        Call(0x98efc0,{i&1,p});
        Call(0x98eee0,{p});
        Call(0x98ef30,{0,p});
        Trace();
        Call(0x991210,{0,p});
        Call(0x98efb0,{0,p});
        Call(0x98efc0,{1,p});
        Call(0x98eee0,{p});
        Call(0x98eee0,{p});
        Call(0x98ef00,{0,p});
        Call(0x98ef30,{0,p});
        Call(0x98ef50,{0,p});
    }
    void Move(U i) {
        U p=Self();
        Call(0x990ed0,{0,p,i%5});
        Call(0x990ef0,{0,p},{i%3});
        Call(0x990f10,{0,i%7,0,0,p});
        Call(0x990f90,{0,i%6,0,0,p});
    }
    void Char(U c) { Call(0x990490,{},{Self(),c}); }
    void Back(U i) {
        U p=Self();
        Call(0x990f10,{0,i%4,0,0,p});
        if (i%3==0) Call(0x990280,{0,0,0,0,p},{i&1});
        if (i%5==0) Call(0x98ea50,{p});
        Call(0x990830,{0,p},{i&1});
    }
    void End() {
        Call(0x983dc0,{0,P(root)});
        Call(0x996090,{0,Self()+0x130},{0});
        Delete(P(root));
    }
    void Font(U i) {
        U font=0;
        if (i%2) Call(0x429430,{0,16},{P(&font),P("Arial")});
        Call(0x98f2d0,{0,Self()},{P(&font)});
        if (font) Call(0x42aaf0,{0,0,0,0,P(&font)});
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::PrepareEdit();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(mauitest::Log));
    int r=mauitest::EditCases<mauitest::Original>(argc,argv);
    maui32::FinishEdit();
    return r;
}

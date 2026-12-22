#include "maui_edit.h"
#include "batchtex.h"
#include "../mauieditdraw_fixture.h"

namespace mauitest {
using namespace maui32;
static U solidType;
static void __stdcall Texture(const batch32::Shared<batch32::Raw>* ref) {
    const auto& t=*ref->ptr;
    if (t.table==solidType) geometry.Solid(Word(P(&t)+0x20));
    else {
        auto& d=*t.data.ptr;
        geometry.Glyph(t.width,t.height,d.first,U(d.last-d.first));
    }
}
static void __stdcall Quad(void* a,void* b,void* c,void* d) { geometry.Quad(a,b,c,d); }
struct Original : Edit {
    void Render(Style style) {
        U p=Self(),renderer[2]{};
        Byte(p+0x150)=style.Shadow();
        Byte(p+0x140)=style.Background();
        Byte(p+0x174)=style.Caret();
        Word(p+0x190)=style.First();Word(p+0x194)=style.Visible();
        Word(p+0x198)=style.SelectionStart();Word(p+0x19c)=style.SelectionEnd();
        Word(p+0x170)=style.Position();
        Word(p+0xf0)=Bits(style.Alpha());Word(p+0xf4)=Bits(style.Fade());
        Word(p+0xf8)=style.Color(0);
        Word(p+0x13c)=style.Color(1);Word(p+0x144)=style.Color(2);
        Word(p+0x148)=style.Color(3);Word(p+0x14c)=style.Color(4);
        Word(p+0x178)=style.Color(5)&0xffffff;Word(p+0x17c)=style.Color(6)&0xff;
        geometry.Word(Call(0x98e810,{p},{style.Color(7)}));
        Call(0x98f4d0,{0,p},{P(renderer),style.i});
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::PrepareEdit();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    Call(0x1063ec0);
    Call(0x1063f00);
    Call(0x10863b0);
    mauitest::Check(bvser32::Word(0x18eae84)==0x7fc00000u);
    unsigned solid[2]{};
    Call(0x44d3d0,{},{P(solid),0});
    mauitest::solidType=bvser32::Word(solid[0]);
    Call(0x44d5f0,{P(solid)});
    HookJump(0x43a9d0,reinterpret_cast<void*>(mauitest::Texture));
    HookJump(0x43aff0,reinterpret_cast<void*>(mauitest::Quad));
    int r=mauitest::DrawCases<mauitest::Original>(argc,argv);
    Call(0x1099ce0);
    Call(0x1099ca0);
    Call(0x1099c60);
    maui32::FinishEdit();
    return r;
}

#include "statvalues.h"
#include "bvser.h"
#include "../editdraw_fixture.h"

namespace editdraw {
using bvser32::Word;
extern "C" __attribute__((used)) U __cdecl LabelAdvance(const char* text) { return Bits(Measure(text)); }
extern "C" __attribute__((used)) void __cdecl DrawTextLine(
        const float* pos,U font,const char* text,U batch,U* x,U* y,U color,U limit) {
    Check(pos[2]==0 && font && batch==1234 && limit==0x7fc00000);
    Check(x[0]==Bits(1) && !x[1] && !x[2] && !y[0] && y[1]==Bits(-1) && !y[2]);
    Emit(text,pos[0],pos[1],color);
}
__attribute__((naked)) static void Width() {
    asm volatile("pushl 4(%esp);call _LabelAdvance;addl $4,%esp;movd %eax,%xmm0;ret $4");
}
__attribute__((naked)) static void Draw() {
    asm volatile("pushl 28(%esp);pushl 28(%esp);pushl 28(%esp);pushl 28(%esp);"
                 "pushl 28(%esp);pushl 28(%esp);pushl 28(%esp);pushl %eax;"
                 "call _DrawTextLine;addl $32,%esp;ret $28");
}
static U color;
static U* __cdecl Solid(U* out,U texture) {
    color=texture;
    out[0]=out[1]=0;
    return out;
}
static void __stdcall Select(U* h) { Check(!h[0] && !h[1]); }
static void __stdcall Rect(U* a,U* b,U* c,U* d) { Quad(color,a,b,c,d); }
struct Original {
    U def[39]{},box[0x110/4]{},font[10]{};
    stats32::Text& Text() { return *reinterpret_cast<stats32::Text*>(P(box)+0x80); }
    U& At(U offset) { return box[offset/4]; }
    explicit Original(Case c) {
        At(0)=0x13a504c;
        At(8)=U(c.Left());At(12)=U(c.Right());At(16)=U(c.Top());At(20)=U(c.Top()+c.Height());
        At(0x7c)=P(def);
        stats32::Init(Text(),c.Value().c_str());
        font[6]=Bits(c.Ascent());font[7]=Bits(c.Descent());
        At(0x9c)=P(font);At(0xdc)=Bits(c.Opacity());At(0xe4)=Bits(c.Alpha());
        At(0xe8)=c.Cursor();At(0xec)=c.Begin();At(0xf0)=c.End();At(0xf4)=c.Focused();
        At(0xf8)=c.First();At(0xfc)=c.Count();
        def[29]=c.Tint();def[30]=c.Selected();def[31]=c.Background();
        def[32]=c.Shadow();def[34]=c.Caret();
    }
    ~Original() { stats32::Take(Text()); }
    U Color(U color,float opacity) { return Call(0xb14bf0,{},{color,Bits(opacity)}); }
    void Draw() { Call(Word(box[0]+12),{0,P(box)},{1234}); }
};
} // namespace editdraw
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x108ed80);
    HookJump(0x42a660,reinterpret_cast<void*>(editdraw::Width));
    HookJump(0x42a4b0,reinterpret_cast<void*>(editdraw::Draw));
    HookJump(0x44d3d0,reinterpret_cast<void*>(editdraw::Solid));
    HookJump(0x43a9d0,reinterpret_cast<void*>(editdraw::Select));
    HookJump(0x43aff0,reinterpret_cast<void*>(editdraw::Rect));
    return editdraw::Run<editdraw::Original>(argc,argv);
}
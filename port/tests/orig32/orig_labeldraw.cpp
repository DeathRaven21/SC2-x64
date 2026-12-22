#include "statvalues.h"
#include "bvser.h"
#include "../labeldraw_fixture.h"

namespace labeldraw {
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
struct Original {
    U def[37]{},label[64]{},font[10]{};
    stats32::Text items[12]{};
    Case c;
    U Id() const { return P(label); }
    U& At(U offset) { return label[offset/4]; }
    U Method(U slot) const { return Word(0x13a51ec+4*slot); }
    explicit Original(Case c):c(c) {
        At(0)=0x13a51ec;
        At(8)=U(c.Left());At(12)=U(c.Right());At(16)=U(c.Top());At(20)=U(c.Top()+c.Height());
        At(0x9c)=P(items);At(0xa0)=P(items+c.Count());At(0xa4)=P(items+12);
        for (int i=0;i<c.Count();++i) stats32::Init(items[i],c.Line(i).c_str());
        At(0xe4)=P(font);At(0xe8)=c.Tint();At(0xec)=P(def);At(0xf0)=c.First();
        At(0xf4)=c.Scrolling();At(0xf8)=Bits(c.Speed());At(0xfc)=Bits(c.Elapsed());
        def[30]=c.Shadow();def[32]=c.Horizontal();def[33]=c.Vertical();
        font[5]=Bits(c.Size());font[6]=Bits(c.Ascent());
        for (U axis:{0u,1u,2u,~0u})
            Check(bool(Call(Method(13),{0,Id()},{axis})&255)==(axis==0));
    }
    ~Original() {
        for (int i=0;i<c.Count();++i) stats32::Take(items[i]);
    }
    void Draw() { Call(Method(3),{0,Id()},{1234}); }
    void Lines(float amount) { Call(Method(15),{0,Id()},{0,Bits(amount)}); }
    void Pages(float amount) { Call(Method(16),{0,Id()},{0,Bits(amount)}); }
    void To(float amount) { Call(Method(17),{0,Id()},{0,Bits(amount)}); }
    void Top() { Call(0xb1c270,{0,Id()}); }
    void Bottom() { Call(0xb1c280,{0,Id()}); }
    void Report() {
        std::array<float,4> range{};
        Check(Call(Method(14),{0,Id()},{P(range.data()),0})==P(range.data()));
        int page=Call(0xb1c2d0,{0,Id()});
        State(int(At(0xf0)),page,range);
    }
};
} // namespace labeldraw
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x108eda0);
    HookJump(0x42a660,reinterpret_cast<void*>(labeldraw::Width));
    HookJump(0x42a4b0,reinterpret_cast<void*>(labeldraw::Draw));
    return labeldraw::Run<labeldraw::Original>(argc,argv);
}
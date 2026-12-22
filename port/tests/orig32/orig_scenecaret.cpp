#include "bvser.h"
#include "statvalues.h"
#include "../scenecaret_fixture.h"

namespace scenecaret {
using bvser32::Word;
static Font font;
extern "C" __attribute__((used)) U __cdecl EditWidth(const char* text) {
    return Bits(font.Width(text));
}
__attribute__((naked)) static void Measure() {
    asm volatile("pushl 4(%esp);call _EditWidth;addl $4,%esp;movd %eax,%xmm0;ret $4");
}
static U __stdcall Glyph(U face,U code) {
    Check(face!=0);
    static U glyph[10]{};
    glyph[6]=Bits(Advance(wchar_t(code)));
    return P(glyph);
}
static int __stdcall Fit(U face,const char* text,float x) {
    Check(face!=0);
    return font.Fit(text,x);
}
struct Original {
    U scene[17]{},definition[39]{},edit[0x110/4]{},face[12]{};
    U Id() const { return P(edit); }
    U& At(U offset) { return edit[offset/4]; }
    U Method(U slot) const { return Word(edit[0]+4*slot); }
    Original() {
        definition[35]=Bits(Period());definition[36]=Bits(Low());definition[37]=Bits(High());
        Check(Call(0xb14c50,{P(scene),0,0,0,Id(),P(definition)})==Id());
        Check(At(0)==0x13a504c && At(0x7c)==P(definition) && At(0x100)==1024);
        Check(!At(0x94) && !At(0x9c) && !At(0xe8) && !At(0xec) && !At(0xf0) && !At(0xf4));
        At(0x100)=Limit();At(8)=LeftEdge();At(12)=LeftEdge()+Width();
        face[1]=2;
        if (WithFont()) At(0x9c)=P(face);
    }
    ~Original() {
        Call(Method(0),{0,Id()},{0});
        Check(face[1]==(WithFont()?1u:2u));
    }
    void Argument(U fn,const char* text) {
        stats32::Text arg{};
        stats32::Init(arg,text);
        if (fn==0xb15bd0) Call(fn,{P(&arg),Id()});
        else Call(fn,{},{Id(),P(&arg)});
        Check(stats32::Take(arg)==text);
    }
    void Set(const char* s) { Argument(0xb15bd0,s); }
    void Clear() { Call(0xb15c40,{0,0,0,0,Id()}); }
    void Move(U n) { Call(0xb172a0,{n,Id()}); }
    void Left(U n) { Call(0xb17340,{0,Id(),n}); }
    void Right(U n) { Call(0xb17360,{0,Id()},{n}); }
    void SelectLeft(U n) { Call(0xb17380,{0,n,0,0,Id()}); }
    void SelectRight(U n) { Call(0xb17400,{0,n,0,0,Id()}); }
    void SelectAll() { Call(0xb15d50,{Id()}); }
    void EraseSelection() { Call(0xb168b0,{0,0,0,0,Id()}); }
    void Deselect() { Call(0xb15d40,{Id()}); }
    void Insert(const char* s) { Argument(0xb16a10,s); }
    void InsertChar(U ch) { Call(0xb16990,{},{Id(),ch}); }
    void Erase(bool forward) { Call(0xb16ca0,{0,Id()},{U(forward)}); }
    void FitLeft(U n) { Call(0xb170d0,{0,0,0,0,Id()},{n}); }
    void FitRight(U n) { Call(0xb16e90,{0,0,0,0,Id()},{n}); }
    void Anchor(U n) { At(0x104)=n; }
    void Pointer(U fn,float x) {
        U event[15]{};event[2]=Bits(x);
        Call(fn,{0,0,0,0,Id()},{P(event)});
    }
    void Drag(float x) { Pointer(0xb17480,x); }
    void Drop(float x) { Pointer(0xb175b0,x); }
    void Focus(bool on) { Call(Method(on?11:12),{0,Id()}); }
    void Tick(float dt) { Call(Method(2),{0,Id()},{Bits(dt)}); }
    void Show() {
        stats32::Text selection{};
        Check(Call(0xb15c70,{},{Id(),P(&selection)})==P(&selection));
        auto& text=*reinterpret_cast<const stats32::Text*>(Id()+0x80);
        State(std::string(text.c_str(),text.size),At(0xe8),At(0xec),At(0xf0),
              Call(0xb16890,{Id()})&255,At(0xf8),At(0xfc),stats32::Take(selection),
              At(0xf4)&255,floats::FromBits(At(0xe0)),floats::FromBits(At(0xe4)));
    }
};
} // namespace scenecaret
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x42a660,reinterpret_cast<void*>(scenecaret::Measure));
    HookJump(0x429ab0,reinterpret_cast<void*>(scenecaret::Glyph));
    HookJump(0x42a6d0,reinterpret_cast<void*>(scenecaret::Fit));
    return scenecaret::Run<scenecaret::Original>(argc,argv);
}
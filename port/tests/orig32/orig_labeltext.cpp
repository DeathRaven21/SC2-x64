#include "script_state.h"
#include "statvalues.h"
#include "bvser.h"
#include "../labeltext_fixture.h"

namespace labeltext {
using bvser32::Word;
using floats::Bits;
script32::State* vm;
U __cdecl Current() { return P(vm->wrapper); }
extern "C" __attribute__((used)) U __cdecl MeasureLabel(const char* text) { return Bits(Measure(text)); }
__attribute__((naked)) static void Width() {
    asm volatile("pushl 4(%esp);call _MeasureLabel;addl $4,%esp;movd %eax,%xmm0;ret $4");
}
struct Original {
    U scene[17]{},definition[37]{},label[64]{},font[12]{};
    Case c;
    U Id() const { return P(label); }
    U& At(U offset) { return label[offset/4]; }
    U Method(U slot) const { return Word(label[0]+slot*4); }
    explicit Original(Case c):c(c) {
        *reinterpret_cast<unsigned char*>(0x18f2508)=c.Whitespace();
        Check(bool(Call(0xb1ab90)&255)==c.Whitespace());
        definition[32]=c.Horizontal();
        definition[33]=c.Vertical();
        definition[35]=c.Wrap()?7:0;
        Check(Call(0xb1aba0,{0,P(scene),0,0,0,P(definition)},{Id(),0})==Id());
        Check(At(0)==0x13a51ec && !At(4) && At(0xec)==P(definition));
        Check(!At(0x90) && !At(0x9c) && !At(0xa0) && !At(0xe4));
        Check(!At(0xf0) && !At(0xf4) && !At(0xf8) && !At(0xfc));
        At(8)=37;At(12)=37+c.Width();
        font[1]=2;
        At(0xe4)=P(font);
        At(0xe8)=c.Color();
        At(0xf4)=c.Scrolling();
        At(0xfc)=Bits(123.25f);
        Check(Call(0xb1ab60,{Id()})==c.Color());
        Check(int(Call(0xb1ab70,{Id()}))==c.Horizontal());
        Check(int(Call(0xb1ab80,{Id()}))==c.Vertical());
    }
    ~Original() {
        Call(Method(0),{0,Id()},{0});
        Check(font[1]==1);
    }
    void Set(const std::string& value) {
        stats32::Text arg{};
        stats32::Init(arg,value.c_str());
        Call(0xb1b3d0,{},{Id(),P(&arg),U(c.Localize()),U(c.Truncate())});
        Check(value==stats32::Take(arg) && !vm->Top());
        Call(Method(2),{0,Id()},{Bits(c.Delta())});
    }
    static void Dump(U location) {
        auto& text=*reinterpret_cast<const stats32::Text*>(location);
        Text(std::string(text.c_str(),text.size));
    }
    void Report() {
        std::printf(" |%08x",At(0xfc));
        Dump(Id()+0x7c);
        std::printf(" %u",(At(0xa0)-At(0x9c))/28);
        for (U p=At(0x9c);p!=At(0xa0);p+=28) Dump(p);
    }
};
} // namespace labeltext
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace labeltext;
    script32::Runtime runtime;
    script32::State state;
    vm=&state;
    bvser32::Redirect();
    Call(0x1090050);
    HookJump(0xac1100,reinterpret_cast<void*>(Current));
    HookJump(0x42a660,reinterpret_cast<void*>(Width));
    Check(!vm->Run(localization));
    return Run<Original>(argc,argv);
}
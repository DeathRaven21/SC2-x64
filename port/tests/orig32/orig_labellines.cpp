#include "statvalues.h"
#include "bvser.h"
#include "../labellines_fixture.h"

namespace labellines {
extern "C" __attribute__((used)) U __cdecl LineMeasure(const char* text,U font) {
    Check(font==0x1234abcd);
    return Measure(text);
}
static __attribute__((naked)) void FontWidth() {
    asm volatile("pushl %edi;pushl 8(%esp);call _LineMeasure;addl $8,%esp;movd %eax,%xmm0;ret $4");
}
struct Original {
    U label[0xec/4]{};
    stats32::Text items[12]{};
    Original() {
        label[0x9c/4]=label[0xa0/4]=P(items);
        label[0xa4/4]=P(items+12);
        label[0xe4/4]=0x1234abcd;
    }
    void Add(const std::string& text) {
        U p=label[0xa0/4];
        reinterpret_cast<stats32::Text*>(p)->capacity=15;
        Call(0x405770,{0,p},{P(text.data()),U(text.size())});
        label[0xa0/4]+=28;
    }
    int Width() { return int(Call(0xb1b6c0,{},{P(label)})); }
    void Remove(U index) { Call(0xb1b720,{0,0,0,0,0,index},{P(label)}); }
    void Dump() {
        for (U p=P(items);p!=label[0xa0/4];p+=28)
            Text(stats32::Take(*reinterpret_cast<stats32::Text*>(p)));
    }
};
} // namespace labellines

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x42a660,reinterpret_cast<void*>(labellines::FontWidth));
    return labellines::Run<labellines::Original>(argc,argv);
}
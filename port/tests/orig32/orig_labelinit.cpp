#include "script_state.h"
#include "statvalues.h"
#include "bvser.h"
#include "bdf.h"
#include "../labelinit_fixture.h"

namespace labelinit {
using bvser32::Word;
using Text=stats32::Text;
script32::State* state;
static U fonts[3][12]{};
U __cdecl Current() { return P(state->wrapper); }
bool __cdecl Script(const char* path,U env) {
    Check(!std::strcmp(path,"/ui/fonts/fonts.lua"));
    U L=state->Get();
    Call(0x46f8c0,{},{L,P("fill")});
    Call(0x4267e0,{0,env});
    return !Call(0xececf0,{},{L,1,0,0});
}
extern "C" __attribute__((used)) U* __cdecl LabelFace(int size,U* out,const char* name) {
    auto id=Acquire(size,name);
    if (id) ++fonts[id][1];
    out[0]=id?P(fonts[id]):0;
    return out;
}
extern "C" __attribute__((used)) U __cdecl LabelMeasure(const char* name) { return Bits(Measure(name)); }
__attribute__((naked)) static void Get() {
    asm volatile("pushl 8(%esp);pushl 8(%esp);pushl %ecx;call _LabelFace;addl $12,%esp;ret");
}
__attribute__((naked)) static void Width() {
    asm volatile("pushl 4(%esp);call _LabelMeasure;addl $4,%esp;movd %eax,%xmm0;ret $4");
}
struct Original {
    script32::State vm;
    U scene[17]{},def[37]{},label[64]{},rect[7]{},manager[13]{};
    U Id() const { return P(label); }
    U& At(U offset) { return label[offset/4]; }
    const char* String(U offset) { return reinterpret_cast<Text*>(Id()+offset)->c_str(); }
    Original() {
        state=&vm;
        Check(!vm.Run(setup));
        for (auto& f:fonts) f[1]=1;
        manager[12]=P(vm.wrapper);
        Word(0x18ca5d0)=P(manager);
        Call(0x108ee50);
        Call(0xb284f0);
        Check(!vm.Top());
    }
    ~Original() {
        Call(0x10bee50);
        Word(0x18ca5d0)=0;
        state=nullptr;
    }
    void Bind(const char* key) {
        Text name{};
        stats32::Init(name,key);
        Call(0xb1c040,{0,Id(),0,0,P(&name)});
        Check(stats32::Take(name)==key);
    }
    void Open(Case c) {
        std::memset(label,0,sizeof(label));
        def[4]=P(rect);def[5]=P("label");def[6]=P("");def[7]=7;def[8]=1;
        rect[1]=c.Width();rect[3]=600;
        def[27]=P(c.Key());def[28]=P(c.Input());def[29]=c.Color();
        def[35]=c.Wrap();def[36]=c.Localize();
        Check(Call(0xb1aba0,{0,P(scene),0,0,0,P(def)},{Id(),0})==Id());
        Call(Word(At(0)+4),{0,Id()});
        Check(!At(4) && At(0xe8)==c.Color() && !vm.Top());
        std::printf(" {%s}",String(0x7c));
        for (U p=At(0x9c);p!=At(0xa0);p+=28)
            std::printf(" [%s]",reinterpret_cast<Text*>(p)->c_str());
    }
    void Report() {
        U id=At(0xe4)==P(fonts[1])?1:At(0xe4)==P(fonts[2])?2:0;
        State(String(0xa8),String(0xc4),int(At(0xe0)),id,fonts[1][1],fonts[2][1]);
    }
    void Close() {
        Call(Word(At(0)),{0,Id()},{0});
        Check(fonts[1][1]==1 && fonts[2][1]==1);
    }
};
} // namespace labelinit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace labelinit;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    Call(0x1090050);
    HookJump(0x503090,reinterpret_cast<void*>(Script));
    HookJump(0xac1100,reinterpret_cast<void*>(Current));
    HookJump(0x429430,reinterpret_cast<void*>(Get));
    HookJump(0x42a660,reinterpret_cast<void*>(Width));
    return Run<Original>(argc,argv);
}
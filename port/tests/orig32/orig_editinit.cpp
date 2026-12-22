#include "script_state.h"
#include "statvalues.h"
#include "bvser.h"
#include "bdf.h"
#include "../editinit_fixture.h"

namespace editinit {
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
extern "C" __attribute__((used)) U* __cdecl EditFace(int size,U* out,const char* name) {
    auto id=Acquire(size,name);
    if (id) ++fonts[id][1];
    out[0]=id?P(fonts[id]):0;
    return out;
}
extern "C" __attribute__((used)) U __cdecl EditMeasure(const char* name) { return Bits(Measure(name)); }
__attribute__((naked)) static void Get() {
    asm volatile("pushl 8(%esp);pushl 8(%esp);pushl %ecx;call _EditFace;addl $12,%esp;ret");
}
__attribute__((naked)) static void Width() {
    asm volatile("pushl 4(%esp);call _EditMeasure;addl $4,%esp;movd %eax,%xmm0;ret $4");
}
struct Original {
    script32::State vm;
    U scene[17]{},def[39]{},edit[0x110/4]{},rect[7]{},manager[13]{};
    U Id() const { return P(edit); }
    U& At(U offset) { return edit[offset/4]; }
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
        Call(0xb15e50,{0,Id(),0,0,P(&name)});
        Check(stats32::Take(name)==key);
    }
    void Open(Case c) {
        std::memset(edit,0,sizeof(edit));
        def[4]=P(rect);def[5]=P("edit");def[6]=P("");def[7]=7;def[8]=1;
        rect[1]=400;rect[3]=30;
        def[28]=P(c.Key());def[29]=c.Color();def[30]=c.Selected();def[31]=c.Background();
        def[32]=c.Shadow();def[33]=P(c.Input());def[34]=c.Caret();
        def[35]=Bits(c.Period());def[36]=Bits(c.Low());def[37]=Bits(c.High());def[38]=c.Limit();
        Check(Call(0xb14c50,{P(scene),0,0,0,Id(),P(def)})==Id());
        Check(At(0)==0x13a504c && At(0x100)==1024 && !At(0xe0));
        Call(Word(At(0)+4),{0,Id()});
        Check(At(4)==1 && At(0x54)==13 && At(0x7c)==P(def) && !vm.Top());
        Check(Call(0xb14c40,{Id()})==Id()+4);
        Box(String(0x80),At(0xe8),At(0xf8),At(0xfc),At(0x100),
            floats::FromBits(CallSSE(0xb14c30,{Id()})));
    }
    void Report() {
        U id=At(0x9c)==P(fonts[1])?1:At(0x9c)==P(fonts[2])?2:0;
        State(String(0xa0),String(0xbc),int(At(0xd8)),id,fonts[1][1],fonts[2][1]);
    }
    void Close() {
        Call(Word(At(0)),{0,Id()},{0});
        Check(fonts[1][1]==1 && fonts[2][1]==1);
    }
};
} // namespace editinit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace editinit;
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
#include "script_state.h"
#include "statvalues.h"
#include "bvser.h"
#include "bdf.h"
#include "../listdraw_fixture.h"

namespace listdraw {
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
__attribute__((naked)) static void Get() {
    asm volatile("pushl 8(%esp);pushl 8(%esp);pushl %ecx;call _LabelFace;addl $12,%esp;ret");
}

extern "C" __attribute__((used)) void __cdecl DrawTextLine(
        const float* pos,U font,const char* text,U batch,U* x,U* y,U color,U limit) {
    Check(pos[2]==0 && font && batch==1234);
    Check(x[0]==Bits(1) && !x[1] && !x[2] && !y[0] && y[1]==Bits(-1) && !y[2]);
    Emit(text,pos[0],pos[1],color,floats::FromBits(limit));
}

__attribute__((naked)) static void DrawLine() {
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
    script32::State vm;
    U scene[17]{},def[37]{},box[0xe0/4]{},rect[7]{},manager[13]{};
    U Id() const { return P(box); }
    U& At(U offset) { return box[offset/4]; }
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
        Call(0xb1cdd0,{0,Id(),0,0,P(&name)});
        Check(stats32::Take(name)==key);
    }
    void Open(Case c) {
        for (U id=1;id<=2;++id) {
            fonts[id][5]=Bits(c.HeightOf(id));
            fonts[id][6]=Bits(c.AscentOf(id));
            fonts[id][9]=Bits(c.LeadingOf(id));
        }
        std::memset(box,0,sizeof(box));
        def[4]=P(rect);def[5]=P("list");def[6]=P("");def[7]=7;def[8]=1;
        rect[0]=U(c.Left());rect[1]=U(c.Right());rect[2]=U(c.Top());rect[3]=U(c.Top()+c.Height());
        def[27]=P(c.Key());def[28]=c.SelectedFlag();def[29]=c.HoverFlag();
        for (U j=0;j<6;++j) def[30+j]=c.Color(j);
        Check(Call(0xb1c450,{0,0,0,0,0,P(def)},{Id(),P(scene)})==Id());
        Check(At(0)==0x13a528c && At(4) && At(0xdc)==Bits(1.f));
        Check(At(0xd0)==~0u && At(0xd4)==~0u && !At(0xd8) && !At(0xbc));
        Call(Word(At(0)+4),{0,Id()});
        Call(Word(At(0)+8),{0,Id()},{Bits(c.Elapsed())});
        for (int j=0;j<c.Count();++j)
            Check(Call(0xb1ced0,{0,0,P(c.Line(j).c_str())},{Id()})==U(j));
        At(0xd0)=U(c.Selected());At(0xd4)=U(c.Hover());At(0xd8)=U(c.Start());
    }
    void Draw() { Call(Word(At(0)+12),{0,Id()},{1234}); }
    void Report() {
        U id=At(0xbc)==P(fonts[1])?1:At(0xbc)==P(fonts[2])?2:0;
        State(String(0x80),String(0x9c),int(At(0xb8)),id,fonts[1][1],fonts[2][1]);
        Metrics(int(At(0xd0)),int(At(0xd4)),At(0xd8),
                CallSSE(0xb1ce60,{Id()}),CallSSE(0xb1ce80,{Id()}));
        Check(!vm.Top());
    }
    void Close() {
        Call(Word(At(0)),{0,Id()},{0});
        Check(fonts[1][1]==1 && fonts[2][1]==1);
    }
};
} // namespace listdraw
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace listdraw;
    (void)&Counter;
    (void)&Frequency;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    Call(0x1090050);
    HookJump(0x503090,reinterpret_cast<void*>(Script));
    HookJump(0xac1100,reinterpret_cast<void*>(Current));
    HookJump(0x429430,reinterpret_cast<void*>(Get));
    HookJump(0x42a4b0,reinterpret_cast<void*>(DrawLine));
    HookJump(0x44d3d0,reinterpret_cast<void*>(Solid));
    HookJump(0x43a9d0,reinterpret_cast<void*>(Select));
    HookJump(0x43aff0,reinterpret_cast<void*>(Rect));
    return Run<Original>(argc,argv);
}
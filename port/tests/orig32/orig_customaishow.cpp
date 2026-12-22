#include "custom_ai_save.h"
#include "../customaishow_fixture.h"

namespace customaishow {
using customaidefs::Byte;
using customaidefs::self;
static constexpr U functions[]={0xc3b420,0xc3b4d0,0xc3b570,0xc3b630,0xc3b690,0xc3b6f0,0xc3b790};
static U screen;
static void __cdecl Transition(U p) {
    Check(p==screen && Byte(p+0x25));Visibility(Byte(p+0x24));
}
extern "C" __attribute__((used)) void __cdecl BindCustomAI(const char* name,U fn) {
    for (U id=0;id<7;++id) if (functions[id]==fn) { Bind(name,id);return; }
    Check(false);
}
static __attribute__((naked)) void Register() {
    asm volatile("pushl 4(%esp);pushl %edi;call _BindCustomAI;addl $8,%esp;ret $4");
}
static void __fastcall Unbind(U,const char* name) { Drop(name); }
static void __stdcall RemoveScene(const char* name) { Remove(name); }
static void __cdecl Redraw() {}

struct Original : customaisave::Original {
    listbox::Raw choices;
    U blocker[41]{},scroll[4][41]{};
    Original() {
        screen=P(scene);
        HookJump(0xb27110,reinterpret_cast<void*>(Register));
        HookJump(0xb27250,reinterpret_cast<void*>(Unbind));
        HookJump(0xb26c20,reinterpret_cast<void*>(RemoveScene));
        HookJump(0xb10f60,reinterpret_cast<void*>(Redraw));
        Field(0x18ca770)=Field(0x18ca66c)=P(reinterpret_cast<void*>(Transition));
        Field(self+0x58)=P(blocker);
        Field(self+0x60)=choices.Id();
        choices.Metrics(20,2);
        choices.data[52]=~0u;
        for (U i=0;i<4;++i) Field(self+0x6c+i*4)=P(scroll[i]);
    }
    ~Original() { Field(0x18ca770)=Field(0x18ca66c)=0; }
    void Status() {
        State(int(Field(self+0x88)),Byte(self+0x20),Byte(self+0x21),Byte(screen+0x24),
              Byte(P(blocker)+0x79),Field(self+0x4c),Field(self+0x50),Field(self+0x64)!=0,
              choices.data[52],Byte(choices.Id()+0x78),(choices.data[50]-choices.data[49])/28,
              Field(self+0x40),Field(self+0x84));
    }
    void Invoke(U id,U element,U key=0) {
        U event[16]{};
        event[6]=key;
        S arg{};
        arg.capacity=15;
        Set(P(&arg),id%2?"long unused event parameter":"0");
        U words[9]{element,P(event)};
        std::memcpy(words+2,&arg,sizeof arg);
        Regs r{};
        Check(call_orig(functions[id],&r,words,9)&255);
        Status();
    }
    void Test(Trial t) {
        customaisave::Session session(Active(t)?t:Trial{},true);
        Byte(P(&session)+0x298)=Active(t);
        Byte(screen+0x24)=Visible(t);
        Byte(screen+0x25)=SceneActive(t);
        Setup(t);
        Check(!vm.Run(validOptions));
        parent[2]=U(t.Left());
        parent[4]=U(t.Top());
        if (t.UseSettings()) SetSettings(t.Config());
        Call(0xc33010,{0,self},{1,U(t.Slot())});
        Status();
        U select=0,range=0;
        for (U cat=Field(self+4);cat!=Field(self+8);cat+=48) {
            for (U pos=Field(cat+32);pos!=Field(cat+36);pos+=4) {
                U p=Field(pos);
                if (Field(p+8)==1 && !select) select=Field(Field(p+0xc8)+0x20);
                if (Field(p+8)==0 && !range) range=Field(Field(p+0x98)+0x1c);
            }
        }
        Invoke(3,P(blocker));Invoke(4,P(blocker));
        if (select) {
            Invoke(0,select);
            choices.data[52]=U(Selected(t));
            Invoke(1,choices.Id());
        }
        if (range) {
            Byte(range+0xb0)=BarActive(t);
            Field(range+0xa4)=floats::Bits(float(t.i%200)*.005f);
            Invoke(2,range,Key(t));
        }
        Dump();
        // Multiple controls can map to each of two different sliders
        // sharing a key. Give them conflicting values in iterator order,
        // independent of how the two process heaps place those widgets.
        if (t.i&2048) {
            U n=0,end=Field(self+0x3c);
            for (U node=Field(end);node!=end;node=Next(node,end)) {
                U option=Field(node+16);
                if (Field(option+8)==0) Field(option+0x4c)=floats::Bits(float(++n)/16.f);
            }
            Check(!n || n==6);
        }
        Invoke(Accept(t)?5:6,P(blocker));
        customaisave::Map(customaisave::Settings(self+0x8c));
        Check(!Byte(self+0x21) && scene[2]==scene[3]);
        HookJump(0xb27250,reinterpret_cast<void*>(customaidefs::Unbind));
        Clear();
        Call(0xc342c0);
        Status();
    }
};
} // namespace customaishow

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    customaidefs::Runtime runtime;
    return customaishow::Run<customaishow::Original>(argc,argv);
}
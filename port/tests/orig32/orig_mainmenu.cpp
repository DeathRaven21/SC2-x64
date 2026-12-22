#include "bvser.h"
#include "statvalues.h"
#include "../mainmenu_fixture.h"

namespace mainmenu {
using bvser32::Word;
constexpr U self=0x18f6ae8;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U scene[0x44/4]{},layers[Count]{},items[Count][0xb0/4]{};
static std::string label;
static U __stdcall Resolve(stats32::Text* text,const char* name,const char* suffix) {
    Check(!*suffix);
    stats32::Init(*text,name);
    return P(text);
}
static U __stdcall LoadScene(const char* alias,const char* name) {
    Load(alias,name);
    return P(scene);
}
static void __stdcall RemoveScene(const char* alias) { Remove(alias); }
static void __cdecl Hidden(U ptr) {
    Check(ptr==P(scene) && !Byte(ptr+0x24) && Byte(ptr+0x25));
    Transition(false);
}
static void __cdecl Shown(U ptr) {
    Check(ptr==P(scene) && Byte(ptr+0x24) && Byte(ptr+0x25));
    Transition(true);
}
extern "C" __attribute__((used)) void __cdecl AddMain(const char* name,U f) {
    constexpr U handlers[]{
        0xc59af0,0xc59bc0,0xc59c30,0xc59ca0,0xc59d50,0xc5a090,0xc59e90,0xc59f80,
        0xc59f10,0xc59ff0,0xc5b190,0xc5a480,0xc5a520,0xc5a660,0xc5a390,0xc5a6f0,
        0xc5a750,0xc5a7e0,0xc5ad00,0xc5aef0,0xc5a5c0,0xc5aa40,0xc5a9c0,0xc5aac0,0xc5afc0
    };
    for (U i=0;i<25;++i) if (handlers[i]==f) { Add(name,i);return; }
    Check(false);
}
static __attribute__((naked)) void Bind() {
    asm volatile("pushl 4(%esp);pushl %edi;call _AddMain;addl $8,%esp;ret $4");
}
static void __fastcall Unbind(U,const char* name) { Drop(name); }
extern "C" __attribute__((used)) U __cdecl MainText(const char* table,const char* key,stats32::Text* text) {
    stats32::Init(*text,Localize(table,key).c_str());
    return P(text);
}
static __attribute__((naked)) void Localized() {
    asm volatile("pushl 4(%esp);pushl %edi;pushl %ecx;call _MainText;addl $12,%esp;ret $4");
}
static void __stdcall Label(U ptr,const stats32::Text* text,U a,U b) {
    Check(ptr==P(items[Version]) && !a && !b);
    label.assign(text->c_str(),text->size);
}
static void __cdecl Close() { std::printf(" close"); }
static void __cdecl Refresh() { std::printf(" refresh"); }
extern "C" __attribute__((used)) void __cdecl MainFocus(U ptr) {
    Check(ptr==P(items[Wheel]) || ptr==0x18f6020);
    Service("focus",ptr==P(items[Wheel]));
}
static __attribute__((naked)) void Focus() {
    asm volatile("pushl %esi;call _MainFocus;addl $4,%esp;ret");
}
static void __stdcall Listen(U f) { Check(f==0xc592e0);Service("frame",true); }
static void __stdcall Ignore(U f) { Check(f==0xc592e0);Service("frame",false); }
static void __cdecl AddUser() { Service("user",true); }
static void __cdecl DropUser() { Service("user",false); }
static void __cdecl AddRequest() { Service("request",true); }
static void __cdecl DropRequest() { Service("request",false); }
static void __cdecl AddResult() { Service("result",true); }
static void __cdecl DropResult() { Service("result",false); }
static void __stdcall Accept(U yes) { Check(yes<2 && Byte(self+4));Service("accept",yes); }
static void __cdecl Select(const stats32::Text* text) { User(text->c_str()); }

struct Original {
    Original() {
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Shown));
        Word(0x18f207c)=0; // no platform user, use the original "Default" path
        HookJump(0xb27830,reinterpret_cast<void*>(Resolve));
        HookJump(0xb26ad0,reinterpret_cast<void*>(LoadScene));
        HookJump(0xb26c20,reinterpret_cast<void*>(RemoveScene));
        HookJump(0xb27110,reinterpret_cast<void*>(Bind));
        HookJump(0xb27250,reinterpret_cast<void*>(Unbind));
        HookJump(0xb27a70,reinterpret_cast<void*>(Localized));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
        HookJump(0xc4b180,reinterpret_cast<void*>(Close));
        HookJump(0xc59960,reinterpret_cast<void*>(Refresh));
        HookJump(0xb28320,reinterpret_cast<void*>(Focus));
        HookJump(0xb27530,reinterpret_cast<void*>(Listen));
        HookJump(0xb275d0,reinterpret_cast<void*>(Ignore));
        HookJump(0xb03130,reinterpret_cast<void*>(AddUser));
        HookJump(0xb03170,reinterpret_cast<void*>(DropUser));
        HookJump(0xaf0460,reinterpret_cast<void*>(AddRequest));
        HookJump(0xaf04a0,reinterpret_cast<void*>(DropRequest));
        HookJump(0xaf04f0,reinterpret_cast<void*>(AddResult));
        HookJump(0xaf0530,reinterpret_cast<void*>(DropResult));
        HookJump(0xaf0610,reinterpret_cast<void*>(Accept));
        HookJump(0xac9c00,reinterpret_cast<void*>(Select));
        for (int i=0;i<Count;++i)
            stats32::Init(*reinterpret_cast<stats32::Text*>(items[i]+22),names[i]);
    }
    ~Original() {
        Word(0x18ca66c)=Word(0x18ca770)=Word(self)=0;
        for (auto& item:items) stats32::Take(*reinterpret_cast<stats32::Text*>(item+22));
    }
    void Start() {
        Byte(0x18f253c)=1;
        Byte(0x18f60e3)=trial.Enabled();
        Byte(0x18f2341)=trial.Available();
        Byte(0x18ca540)=trial.Controller();
        Byte(P(scene)+0x24)=trial.Visible();
        Byte(P(scene)+0x25)=trial.Active();
        scene[2]=scene[3]=P(layers);
        scene[4]=P(layers+Count);
        for (int i=0;i<Count;++i) {
            Byte(P(items[i])+0x78)=trial.Shown(i);
            if (trial.Has(i)) { Word(scene[3])=P(items[i]);scene[3]+=4; }
        }
        Byte(self+4)=1;
        items[Wheel][0x98/4]=0;
        label.clear();
        Call(0xc58bf0);
        Check(Word(self)==P(scene) && !Byte(self+4));
        U mask=0;
        for (int i=0;i<Count;++i) if (Byte(P(items[i])+0x78)) mask|=1u<<i;
        Controls(label,items[Wheel][0x98/4],mask);
    }
    void Activate(bool show) {
        Call(0xc59130,{0,self},{U(show)});
        Status(Byte(self+4),Byte(P(scene)+0x24),Byte(0x18f253c));
    }
    void Stop() { Call(0xc59010); }
};
} // namespace mainmenu

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return mainmenu::Run<mainmenu::Original>(argc,argv);
}

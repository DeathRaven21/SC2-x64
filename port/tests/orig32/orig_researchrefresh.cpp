#include "research_panel.h"
#include "frontend_scene.h"
#include "../researchrefresh_fixture.h"

namespace researchrefresh {
using bvser32::Word;
using frontend32::Byte;
using frontend32::Check;
static void __cdecl Points() {}
static auto& String(U p) { return *reinterpret_cast<stats32::Text*>(p); }
static void __fastcall Item(U p,U,U init) {
    Check(!init);
    Refresh(String(p+0x58).c_str());
}
extern "C" __attribute__((used)) void __cdecl ResearchLineImage(U p,const char* path) {
    Paint(String(p+0x58).c_str(),path);
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl 4(%esp);pushl %edi;call _ResearchLineImage;addl $8,%esp;ret $4");
}
extern "C" __attribute__((used)) void __cdecl ResearchButton(U p,const char* normal,const char* down,
                                                             const char* over,const char* disabled) {
    std::printf("button:%s=%s/%s/%s/%s ",String(p+0x58).c_str(),normal,down,over,disabled);
}
static __attribute__((naked)) void Button() {
    asm volatile("pushl 12(%esp);pushl 12(%esp);pushl 12(%esp);pushl %edx;pushl %esi;"
                 "call _ResearchButton;addl $20,%esp;ret $12");
}
struct Client : researchpanel::Original {
    frontend32::Control buttons[3],icons[3],lines[3];
    frontend32::Scene tree;
    U items[6]{};
    explicit Client(const Plan& p):Original(p) {
        Run(prerequisites[p.index%5]);
        tree.Reset(true,true);
        Word(0x18f458c)=tree.Address();
        Word(0x18f46f0)=0x11223344;
        Word(0x18f46f4)=0x55667788;
        stats32::Init(String(0x18f46a4),active);
        stats32::Init(String(0x18f46c0),inactive);
        blueprint32::Get(P(ui.wrapper),reinterpret_cast<U*>(0x18f45d0),"frames");
        for (U k=0;k<3;++k) {
            buttons[k].Init(names[k]);
            icons[k].Init(("icon_"+std::string(names[k])).c_str());
            lines[k].Init(wires[k]);
            U b=items[2*k]=buttons[k].Address();
            Word(b+0x54)=7;
            Word(b+0x50)=p.tech+k;
            items[2*k+1]=icons[k].Address();
            tree.Add(buttons[k]);
            if ((p.index+k)%7) tree.Add(icons[k]);
            if ((p.index+k)%11) tree.Add(lines[k]);
        }
        Word(0x18f4714)=P(items);
        Word(0x18f4718)=P(items+6);
    }
    ~Client() {
        stats32::Take(String(0x18f46a4));
        stats32::Take(String(0x18f46c0));
        blueprint32::Release(reinterpret_cast<U*>(0x18f45d0));
        Word(0x18f4714)=Word(0x18f4718)=0;
        Byte(0x18f4588)=0;
    }
    void Update(bool open) {
        Byte(0x18f4588)=open;
        Call(0xbfd9c0);
        Call(0xbfde40);
        for (auto& e:icons) Show(Word(e.Address()+0xc4));
    }
};
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    army32::RegisterConstants();
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    for (auto ctor:{0x108e0e0,0x108e0f0,0x108e100,0x108e110,0x108e120,0x108e130,0x108e140})
        Call(ctor);
    HookJump(0xbfe960,reinterpret_cast<void*>(researchrefresh::Points));
    HookJump(0xbfe220,reinterpret_cast<void*>(researchrefresh::Item));
    HookJump(0xb17f00,reinterpret_cast<void*>(researchrefresh::Image));
    HookJump(0xb102c0,reinterpret_cast<void*>(researchrefresh::Button));
    int result=researchrefresh::Execute<researchrefresh::Client>(argc,argv);
    army32::ReleaseConstants();
    return result;
}

#include "research_panel.h"
#include "frontend_scene.h"
#include "../researchrollover_fixture.h"

namespace researchrollover {
using bvser32::Word;
using frontend32::Byte;
static auto& String(U p) { return *reinterpret_cast<stats32::Text*>(p); }
static U wrapper;
static U __cdecl Current() { return wrapper; }
static void __cdecl Empty() {}
static void __cdecl Show(U p) { Check(p==Word(0x18f4590));Shown(); }
static void __stdcall Set(U p,const stats32::Text* value,U wrap,U lines) {
    Check(p && !wrap && !lines);
    Label(String(p+0x58).c_str(),std::string(value->c_str(),value->size));
}
struct Fixture : researchpanel::Original {
    frontend32::Scene tree,tip;
    frontend32::Control widgets[count];
    explicit Fixture(const Plan& p):Original(p) {
        wrapper=P(ui.wrapper);
        Call(0xc02e30,{},{0x18f473c});
        Run(script);
        Run(("details("+std::to_string(p.index)+")").c_str());
        tree.Reset(true,true);
        tip.Reset(p.Visible(),p.Active());
        for (U j=0;j<count;++j) {
            auto& e=widgets[j];
            e.Init(controls[j]);
            e.Flag(0x78)=j!=4 && j!=5;
            (j<background?tree:tip).Add(e);
            int x=j==background?7:p.Left()+int(j)*117;
            int y=j==background?15:p.Top()+int(j)*41;
            Word(e.Address()+8)=x;
            Word(e.Address()+12)=x+(j==background?113:p.Width());
            Word(e.Address()+16)=y;
            Word(e.Address()+20)=y+(j==background?71:p.Height());
        }
        Word(0x18f458c)=tree.Address();
        Word(0x18f4590)=tip.Address();
        Word(0x18f46e0)=widgets[0].Address();
        Byte(0x18ca540)=p.Pad();
        Word(0x18ca770)=reinterpret_cast<U>(Show);
    }
    ~Fixture() {
        Word(0x18f4590)=Word(0x18f46e0)=Word(0x18ca770)=0;
        Call(0xbf84d0,{},{0x18f473c});
        wrapper=0;
    }
    void Enter(unsigned index) {
        Call(0xbfea90,{},{widgets[index].Address()});
        Check(!ui.Top() && !Word(0x18f46e0));
        U flags=0;
        for (U k=0;k<count;++k) flags|=U(widgets[k].Flag(0x78))<<k;
        auto bg=widgets[background].Address();
        State(tip.Visible(),flags,Word(bg+8),Word(bg+16),Word(bg+12),Word(bg+20));
    }
    void LoseFocus() { view.Focus(-1); }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace researchrollover;
    stats32::PrepareValues(true);
    army32::RegisterConstants();
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    Call(0x1091590);
    for (auto ctor:{0x108e0e0,0x108e0f0,0x108e100,0x108e110,0x108e120,0x108e130,0x108e140})
        Call(ctor);
    frontend32::localize=Local;
    HookJump(0xb27a70,reinterpret_cast<void*>(frontend32::Localized));
    HookJump(0xac1100,reinterpret_cast<void*>(Current));
    HookJump(0xbfe960,reinterpret_cast<void*>(Empty));
    HookJump(0xbfde40,reinterpret_cast<void*>(Empty));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Set));
    int result=Run<Fixture>(argc,argv);
    army32::ReleaseConstants();
    return result;
}

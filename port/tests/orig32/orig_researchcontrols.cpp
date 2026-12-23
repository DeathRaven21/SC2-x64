#include "research_panel.h"
#include "frontend_scene.h"
#include "../researchcontrols_fixture.h"
#include <cstring>

namespace researchcontrols {
using bvser32::Word;
using frontend32::Byte;
static auto& String(U p) { return *reinterpret_cast<stats32::Text*>(p); }
static U wrapper,group,device,ops[15]{},width,height;
static std::map<U,std::string> images;
static U __cdecl Current() { return wrapper; }
static U __cdecl Device() { return P(&device); }
static U __thiscall Width(U,U head) { Check(!head);return width; }
static U __thiscall Height(U,U head) { Check(!head);return height; }
static void __cdecl Empty() {}
static void Focus(U element) { FocusName(String(element+0x58).c_str()); }
static void __stdcall Rollover(U p) { Tooltip(String(p+0x58).c_str()); }
static void __fastcall Refresh(U p,U,U init) {
    Check(!init);
    std::printf(" refresh:%s",String(p+0x58).c_str());
}
extern "C" __attribute__((used)) void __cdecl ResearchControlImage(U p,const char* path) {
    images[p]=path;
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl 4(%esp);pushl %edi;call _ResearchControlImage;addl $8,%esp;ret $4");
}
extern "C" __attribute__((used)) void __cdecl ResearchButton(U p,const char* normal,const char* down,
                                                             const char* over,const char* disabled) {
    Check(!std::strcmp(normal,over) && !std::strcmp(normal,disabled));
    images[p]=normal;
    std::printf(" %s=%s/%s",String(p+0x58).c_str(),normal,down);
}
static __attribute__((naked)) void Button() {
    asm volatile("pushl 12(%esp);pushl 12(%esp);pushl 12(%esp);pushl %edx;pushl %esi;"
                 "call _ResearchButton;addl $20,%esp;ret $12");
}
static void __stdcall Label(U p,const stats32::Text* value,U wrap,U lines) {
    Check(!wrap && !lines);
    images[p]=value->c_str();
}
static void Actions(U node,U end) {
    if (node==end) return;
    Actions(Word(node),end);
    for (U i=Word(node+20);i!=Word(node+24);i+=56)
        std::printf(" %u:%s=%s",Word(node+12),String(i).c_str(),String(i+28).c_str());
    Actions(Word(node+8),end);
}
static void DumpList(U vec) {
    for (U it=Word(vec+4);it!=Word(vec+8);it+=4) {
        U e=Word(it);
        float rotation;
        std::memcpy(&rotation,reinterpret_cast<void*>(e+0x20),4);
        Dump(String(e+0x58).c_str(),int(Word(e+8)),int(Word(e+12)),int(Word(e+16)),int(Word(e+20)),
             Word(e+0x4c),Word(e+0x50),Word(e+0x40)==group,Byte(e+0x78),Byte(e+0x79),Byte(e+0x7a),
             rotation,images[e]);
        U style=Word(e+0x48);
        Check(style && Word(style+0x44)==width/2-Word(e+8) && Word(style+0x48)==1);
        Check(Word(style+0x4c)==height/2-Word(e+16) && Word(style+0x50)==1);
        if (styled && Word(e+0x4c)==1001) Color(Word(e+0xc4));
        if (styled && Word(e+0x4c)==1000) Enabled(Byte(e+0x9d));
        U head=Word(e+0x38);
        if (head) Actions(Word(head+4),head);
    }
}
struct Globals {
    Globals() { Check(Call(0xbf8260)==0x18f4588); }
};
struct Client : Globals,researchpanel::Original {
    frontend32::Scene tree;
    frontend32::Control frame,bg,radio,items,tooltip;
    U children[48]{};
    explicit Client(const Plan& p):Original(p) {
        wrapper=P(ui.wrapper);
        Run(script);
        Run(p.Change().c_str());
        tree.Reset(true,true);
        frame.Init("grid_frame");tree.Add(frame);
        bg.Init("bg");tree.Add(bg);
        radio.Init("rg_unit_type");tree.Add(radio);
        items.Init("g_research_items");tree.Add(items);
        tooltip.Init("g_tooltip");tree.Add(tooltip);
        group=items.Address();
        Word(group+0x28)=Word(group+0x2c)=P(children);
        Word(group+0x30)=P(children+48);
        width=p.Width();height=p.Height();
        Word(frame.Address()+8)=p.Left();
        Word(frame.Address()+16)=p.Top();
        Word(0x18f458c)=tree.Address();
        Byte(0x18ca540)=p.Pad();
        stats32::Init(String(0x18f250c),"jp");
        stats32::Init(String(0x18f45f8),p.Pad()?"x360_researchtree":"pc_researchtree");
        stats32::Init(String(0x18f4614),"UEF");
        stats32::Init(String(0x18f4630),"LAND");
        stats32::Init(String(0x18f464c),"UEF_LAND");
        blueprint32::Get(wrapper,reinterpret_cast<U*>(0x18f45bc),"research_layout");
        Call(0xbf9ca0);
        Check(Word(0x18f46e4)==frame.Address());
    }
    void Build(bool open,bool forced) {
        images.clear();
        Byte(0x18f4588)=open;
        Byte(0x18f470a)=1;
        Call(0xbfb400,{},{U(forced)});
        std::printf(" %u.%u",Byte(0x18f470a),(Word(group+0x2c)-P(children))/4);
        DumpList(0x18f4710);
        DumpList(0x18f4720);
        if (open) {
            Call(0xbfff80);
            std::printf(" shown:%d",tooltip.Flag(0x78));
        }
    }
    ~Client() {
        Call(0x405660,{0,0x18f4614},{P("none")});
        Call(0xbfb400,{},{0});
        Check(Word(group+0x2c)==P(children));
        Check(tree.data[3]==P(tree.items+5));
        stats32::Take(String(0x18f250c));
        Word(0x18f458c)=0;
        Call(0xbf8530);
        wrapper=0;
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace researchcontrols;
    stats32::PrepareValues(true);
    army32::RegisterConstants();
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    Call(0x1065f10);
    Call(0x108ee50);
    for (auto ctor:{0x108e0e0,0x108e0f0,0x108e100,0x108e110,0x108e120,0x108e130,0x108e140})
        Call(ctor);
    device=P(ops);
    ops[6]=reinterpret_cast<U>(Width);
    ops[7]=reinterpret_cast<U>(Height);
    frontend32::focus=Focus;
    HookJump(0xb28320,reinterpret_cast<void*>(frontend32::Focus));
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0xac1100,reinterpret_cast<void*>(Current));
    HookJump(0xbfe960,reinterpret_cast<void*>(Empty));
    HookJump(0xbfde40,reinterpret_cast<void*>(Empty));
    HookJump(0xb1c040,reinterpret_cast<void*>(Empty));
    HookJump(0xbfea90,reinterpret_cast<void*>(Rollover));
    HookJump(0xb10000,reinterpret_cast<void*>(Empty));
    HookJump(0xb102c0,reinterpret_cast<void*>(Button));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
    HookJump(0xb17f00,reinterpret_cast<void*>(Image));
    int result=Execute<Client>(argc,argv,true);
    HookJump(0xbfe220,reinterpret_cast<void*>(Refresh));
    result|=Execute<Client>(argc,argv,false);
    Call(0x10bee50);
    Call(0x109b920);
    army32::ReleaseConstants();
    return result;
}

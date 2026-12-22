#include "frontend_scene.h"
#include "user_order.h"
#include "../researchfactions_fixture.h"
#include <cstring>

namespace researchfactions {
using bvser32::Word;
using frontend32::Byte;
using frontend32::Check;
static auto& String(U p) { return *reinterpret_cast<stats32::Text*>(p); }

struct Original;
static Original* active;
static U __thiscall Unit(void* p) { return P(p); }
static U __thiscall Blueprint(void* iface) { return Word(P(iface)+4); }

struct Original {
    static constexpr U available=0x18f4748;
    frontend32::Scene tree;
    frontend32::Control widgets[4];
    std::string path[2];
    U session[0x540/4]{},army[0x300/4]{},owners[2]{};
    U bp[slots][0x700/4]{},units[slots][0x200/4]{};
    U vtbl[4]{},interfaceVtbl[9]{};
    explicit Original(Plan p) {
        active=this;
        Call(0x5e0850,{0,0,0,0,available});
        tree.Reset(true,true);
        for (U i=0;i<4;++i) {
            widgets[i].Init(controls[i]);
            tree.Add(widgets[i]);
        }
        Word(0x18ca63c)=P(session);
        Word(0x18f458c)=tree.Address();
        Byte(0x18f470a)=0;
        stats32::Init(String(0x18f4614),names[p.current]);
        owners[0]=owners[1]=P(army);
        session[0x408/4]=P(owners);
        session[0x4c0/4]=U(p.focus);
        army[0x188/4]=U(p.faction);
        vtbl[3]=reinterpret_cast<U>(Unit);
        interfaceVtbl[8]=reinterpret_cast<U>(Blueprint);
        for (U k=0;k<slots;++k) {
            units[k][0]=P(vtbl);
            units[k][1]=(p.station>>k)&1;
            units[k][0x180/4]=(p.owned>>k&1)?P(army):0;
            units[k][0x1c0/4]=P(interfaceVtbl);
            units[k][0x1c4/4]=P(bp[k]);
            stats32::Init(String(P(bp[k])+0x6b4),blueprints[k]);
        }
    }
    ~Original() {
        Call(0x5e0110,{available});
        for (auto& def:bp) stats32::Take(String(P(def)+0x6b4));
        stats32::Take(String(0x18f4614));
        Word(0x18ca63c)=Word(0x18f458c)=0;
        active=nullptr;
    }
    void Target(bool selected,U cursor,U mask) {
        orders32::Selection local;
        for (U j=0;j<4;++j) if (mask>>j&1) local.Append(P(units[j]));
        std::memcpy(session+0x4cc/4,local.data,sizeof local.data);
        session[0x51c/4]=cursor<slots?P(units[cursor])+8:0;
        bool ok=Call(0xbfab80,{},{U(selected)})&255;
        Chosen(ok,String(0x18f4614).c_str());
        std::memset(session+0x4cc/4,0,sizeof local.data);
    }
    void LoseFocus() { session[0x4c0/4]=~0u; }
    void Update(int direction) {
        if (!direction) { Call(0xbfb040);Call(0xbfb350); }
        else Call(direction>0?0xc021e0:0xc02010);
        Print(Word(available+8),widgets[0].Flag(0x78),widgets[1].Flag(0x78),
              reinterpret_cast<const char*>(Call(0xbf8080)),Byte(0x18f470a),path[0],path[1]);
    }
};

extern "C" __attribute__((used)) void __cdecl ResearchStationQuery(U* out,U scene,U mask) {
    Check(scene==P(active->session)+0x68 && mask==0x100);
    U* items=reinterpret_cast<U*>(out[0]);
    for (U k=0;k<slots;++k) items[k]=P(active->units[k]);
    out[1]=P(items+slots);
}
static __attribute__((naked)) void Query() {
    asm volatile("pushl 8(%esp);pushl 8(%esp);pushl %eax;call _ResearchStationQuery;"
                 "addl $12,%esp;ret $8");
}
extern "C" __attribute__((used)) U __cdecl ResearchStationCategory(U unit,stats32::Text* name) {
    Check(!std::strcmp(name->c_str(),"RESEARCHSTATION"));
    return Word(unit+4);
}
static __attribute__((naked)) void Category() {
    asm volatile("pushl %eax;pushl %ecx;call _ResearchStationCategory;addl $8,%esp;ret");
}
extern "C" __attribute__((used)) void __cdecl ResearchStationImage(U target,const char* name) {
    U index=target==active->widgets[2].Address()?0:1;
    Check(target==active->widgets[2+index].Address());
    active->path[index]=name;
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl 4(%esp);pushl %edi;call _ResearchStationImage;addl $8,%esp;ret $4");
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x534de0,reinterpret_cast<void*>(researchfactions::Query));
    HookJump(0xaacdb0,reinterpret_cast<void*>(researchfactions::Category));
    HookJump(0xb17f00,reinterpret_cast<void*>(researchfactions::Image));
    return researchfactions::Run<researchfactions::Original>(argc,argv);
}

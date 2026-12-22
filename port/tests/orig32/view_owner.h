#pragma once
#include "camera_region.h"
#include "maui_control.h"
#include "../viewowner_fixture.h"

namespace viewowner {
using bvser32::Word;
using bvser32::Slot;
using maui32::Byte;
static Plan plan{};
static U owner;
static U __thiscall DeleteCamera(U* previous,U flags) {
    Check(flags==1 && Word(previous[1])==previous[2]);
    ++previous[3];
    return P(previous);
}
static U __thiscall EventHandler(U self) { owner=self;return self; }
static void __thiscall FreeHandler(U self) { Check(self==owner); }
static U __thiscall FreeTimer(U* self,U flags) {
    Check(flags==1 && self[2]==owner);
    std::printf(" -%u",self[3]);
    U address=P(self);
    Call(0xbbc8a0,{},{address});
    return address;
}
static U __thiscall Timer(U* self,U parent,U id) {
    static U slots[]{0,P(reinterpret_cast<void*>(FreeTimer))};
    self[0]=P(slots);self[2]=parent;self[3]=id;
    Check(owner==parent);
    std::printf(" +%u",id);
    return P(self);
}
static int __thiscall Preference(U*,const stats32::Text& key,int fallback) {
    return plan.Preference(key.c_str(),fallback);
}
static const char* String(U address) { return reinterpret_cast<stats32::Text*>(address)->c_str(); }
struct Probe : maui32::State {
    terrain32::Map heights{256,256};
    U map[0x1578/4]{P(&heights),0,0,0,256,256},session[0x600/4]{},army[0x200/4]{},player=P(army);
    U control[0x160/4]{},link[0x40/4]{},terrain[4]{},client[0x40/4]{},viewport[0xce8/4]{};
    U slots[10]{},preferences=P(slots),registry=Call(0x9c12a0),view=0;
    Probe() {
        slots[4]=slots[9]=P(reinterpret_cast<void*>(Preference));
        Word(0x18f1c90)=P(&preferences);
        Word(0x18ca63c)=P(session);
        session[0x28/4]=client[0x30/4]=P(vm.wrapper);
        session[0x408/4]=P(&player);
        session[0x34/4]=P(link);link[0x34/4]=P(terrain);terrain[1]=P(map);
        Word(0x18ca5d0)=P(client);
        Word(0x18ca588)=P(viewport);
        Call(Slot(0x18ecdac,0),{0,0x18ecdac},{P(vm.wrapper)});
        Run(script);
        Construct(P(control),"top");
        Root(P(control));
        // The initial script-object metatable lookup leaves a nil on the stack.
        Check(vm.Top()==1 && !Word(Word(vm.Get()+0x20)-8));
        Call(0x426690,{},{vm.Get(),1});
    }
    ~Probe() {
        Delete(P(control));
        Call(0xa056b0,{0,0,0,0,P(viewport)+0xc70});
        Call(0x9c0ff0);
        Word(0x18f1c90)=Word(0x18ca63c)=Word(0x18ca5d0)=Word(0x18ca588)=Word(0x18ca540)=0;
    }
    void Create(Plan p) {
        plan=p;
        Word(0x18ca540)=plan.Pad();
        Word(0x151de08)=floats::Bits(plan.LOD());
        Word(P(control)+0x148)=plan.Head();
        Run(("i="+std::to_string(plan.n)+" layer={}").c_str());
        U table[5]{};
        Global(table,"layer");
        owner=view=Call(0xefe00e,{},{0x91c});
        std::memset(reinterpret_cast<void*>(view),0,0x91c);
        Check(Call(0xc1ebb0,{},{view,P(table),P(control),P(plan.Name()),U(plan.Priority()),
                                  U(plan.Mini()),P(plan.Track())})==view);
        maui32::State::Release(table);
        Check(Word(view)==0x13b014c && Word(view+0x28)==0x13b017c && Word(view+0x158)==0x13b01f0);
        Check(!vm.Top());
        Print(Word(0x18f24c8));
    }
    void Trace() {
        U camera=Word(view+0x15c),entry=viewport[0xc74/4],ref[2]{};
        Check(camera && Word(camera)==0x1393e24 && Word(camera+0x5e4)==P(map));
        Check(Word(registry+8)==Word(registry+4)+4 && Word(Word(registry+4))==camera);
        Check(entry && viewport[0xc78/4]==entry+12 && Word(entry)==view+0x158);
        Check(Word(view+0x7d0)==P(session) && Word(view+0x7dc)==P(session));
        Check(Call(Slot(view+0x28,1),{0,view+0x28},{P(ref)})==P(ref) && ref[0]==view && ref[1]==0x18f5650);
        std::printf(" %s/%s/%s/%s",String(view+0x13c),String(camera+0x5c8),String(view+0x888),String(view+0x8c0));
        Print(Word(entry+4));Print(Word(entry+8));
        for (U off:{0x160,0x164,0x168,0x16c,0x174,0x918}) Print(Word(view+off));
        for (U off:{0x113,0x170,0x171,0x854,0x855,0x856,0x860,0x866,0x8b4,0x8b5,0x8b6,0x8bc,0x8e1,0x914})
            Print(U(Byte(view+off)));
        Print(U(Word(0x18f3b28)==view));Print(U(Word(0x18f3dac)==view));
        Print(U(Word(camera+4)!=camera+4));Print(U(Byte(camera+0xc01)));
        Print(Word(camera+0x5e8+0x520));Print(Word(camera+0x60+0x520));
        for (U a:{0x151de20,0x151de30,0x151de3c,0x151de70,0x151de74,0x151de78,0x151de7c}) Print(Word(a));
        for (U a:{0x18cad42,0x151dc45,0x151dc46}) Print(U(Byte(a)));
        Check(bool(Byte(camera+0xcd8))!=plan.Mini() && bool(Byte(camera+0x10ec))!=plan.Mini());
    }
    void Release() {
        if (plan.n%2) Check(Call(Slot(view+0x28,2),{0,view+0x28},{1})==view);
        else Check(Call(Slot(view,1),{0,view},{1})==view);
        Check(!Word(0x18f24c8) && !vm.Top());
        Check(Word(registry+8)==Word(registry+4) && viewport[0xc74/4]==viewport[0xc78/4]);
        Check(Word(0x18f56bc)==0x18f56bc);
        Word(0x18f3b28)=Word(0x18f3dac)=0;
    }
};

inline void Setup() {
    stats32::PrepareValues(true);
    for (U f:{0x1085ee0,0x1085ec0,0x1085c40,0x1085c60,0xb5d550,0x10863d0,0x10863f0,0x1086410,
              0x1092970,0x1092990,0x108bb00,0xb661b0}) Call(f);
    HookJump(0xcc6540,reinterpret_cast<void*>(EventHandler));
    HookJump(0xcc9100,reinterpret_cast<void*>(FreeHandler));
    HookJump(0x9a3090,reinterpret_cast<void*>(Timer));
    Check(Call(0xc1d140)==0x18f5650 && Word(0x18f5658)==0x91c);
    Check(Call(0xc2b1e0)==0x18f5650);
    U copy[2]{},a=0,slots[]{P(reinterpret_cast<void*>(DeleteCamera))};
    U old[]{P(slots),P(&a),P(copy),0};
    Call(0xc2b000,{0,0,P(&a)},{P(old)});
    Check(a==P(old));
    Call(0xc2b000,{0,0,P(&a)},{P(copy)});
    Check(a==P(copy) && old[3]==1);
    Check(!std::strcmp(reinterpret_cast<const char*>(Call(0xc1e3d0)),"CUIWorldView"));
    for (bool destroy:{false,true}) {
        U temporary[0x78/4]{};
        Call(0xb5cb00,{0,P(temporary)});
        temporary[0]=Word(0x18f5650);
        if (destroy) Check(Call(0xc1e3e0,{0,P(temporary)},{0})==P(temporary));
        else Call(0xc1e430,{},{P(temporary)});
    }
    Call(0xc2b720);
    Check(Word(0x18f24c8)==0xc28210);
    Call(0xc2b710);
    Check(!Word(0x18f24c8));
}
inline void Finish() {
    for (U f:{0x10bce70,0x10c0630,0x10c05f0,0x10b95f0,0x10b95e0,0x10b95d0,0x10b93f0,0x10b93e0}) Call(f);
}
} // namespace viewowner

#include "weapon_script.h"
#include "unit_runtime.h"
#include "height_map.h"
#include "engine_stats.h"
#include "../firetask_fixture.h"

namespace firetask {
using bvser32::Word;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Attacker {
    U methods[42]{},vt=P(methods);
    static void __thiscall Waiting(U*,U,bool waiting) { std::putchar(waiting?'w':'r'); }
    static bool __thiscall Melee(U*) { return false; }
    Attacker() {
        methods[40]=P(reinterpret_cast<void*>(Waiting));
        methods[41]=P(reinterpret_cast<void*>(Melee));
    }
};
struct Silo {
    U methods[6]{0,0,0,0,0,P(reinterpret_cast<void*>(Ammo))},vt=P(methods),amount=0;
    static U __thiscall Ammo(U* self,int slot) { Check(slot==0);std::putchar('a');return self[1]; }
};
struct Original : weaponvm::Script {
    terrain32::Map heights{8,8};
    U map[0x1540/4]{P(&heights)},sim[0x940/4]{};
    unit32::Unit owner;
    U u=owner.Obj(),body[0x900/4]{},bp[0x3c0/4]{};
    Attacker attack;
    Silo silo;
    scripttask32::Stage stage;
    U task[10]{},t=P(task),thread=0;
    Original() : Script(setup) {
        Check(!taskcounts32::Count(0x7e71b0));
        U empty[10]{};
        Call(0x7dcba0,{},{P(empty)});
        Check(!empty[3] && !empty[7] && !empty[8] && !empty[9]);
        Check(taskcounts32::Count(0x7e71b0)==1);
        Call(0x7dcc20,{0,P(empty)},{0});
        Word(P(sim)+0x8d0)=P(map);
        Word(u+0x19c)=P(body);Word(u+0x1ac)=P(sim);
        Word(u+0x848)=P(&attack.vt);Word(u+0x860)=P(&silo.vt);
        Byte(P(bp)+0x139)=1;Word(P(bp)+0x84)=6;Word(P(bp)+0xc8)=Bits(180);
        Word(P(bp)+0x2e8+24)=15;
        Word(w+0x44)=P(sim);Word(w+0x48)=P(bp);Word(w+0x50)=P(&attack.vt);
        Word(w+0x54)=u;Word(w+0x58)=t;Word(w+0x7c)=1;
        Word(w+0xd0)=Bits(100);
        Check(Call(0x7dcc90,{0,0,0,0,0,w},{t})==t);
        Check(task[7]==u && task[8]==w && !task[9] && taskcounts32::Count(0x7e71b0)==1);
        thread=Call(0x408e30,{0,0,0,0,t,P(stage.data)},{0});
    }
    ~Original() {
        stage.Destroy();
        Call(0x7dcc40,{},{t});
        Check(!taskcounts32::Count(0x7e71b0));
        Call(0x4034a0,{0,P(bp)+0x2e8});
    }
    void Label(const char* name) {
        if (name) Call(0x405770,{0,P(bp)+0x2e8},{P(name),U(std::strlen(name))});
        Word(w+0xa4)=name ? P(bp):0;
        stats32::Text label{};
        Call(0x692990,{w+0xa4,0,0,0,P(&label)});
        std::printf("{%s}",label.c_str());
        Call(0x4034a0,{0,P(&label)});
    }
    void Reset(const Sample& s) {
        Call(0x408250,{t,0},{0});
        Word(thread+0x14)=3;task[9]=s.ticks;
        Byte(u+0x9b2)=0;Word(u+0x318)=s.busy?1u<<13:0;
        Word(u+0x740)=s.state;Byte(P(bp)+0x130)=s.manual;silo.amount=s.ammo;
        Word(w+0xa0)=0;Byte(w+0x10d)=s.ready;Byte(w+0x10f)=s.clear;
        Word(w+0xbc)=Bits(s.rate);Word(w+0xcc)=Bits(s.inRange?100.f:1.f);
        Word(w+0x5c)=s.valid?2:0;Word(w+0x68)=Word(w+0x70)=Bits(2);
        if (!s.active) Call(0x4087f0,{thread});
    }
    void Enable(bool value) { Call(0x7de660,{0,0,0,0,w},{U(value)}); }
    void Execute() { Print(Call(0x7dcd10,{0,t})); }
    void Tick() { stage.Tick(); }
    void Trace() {
        Print(U(Byte(thread+0x18))+2*U(Byte(w+0x10c))+4*U(Byte(u+0x9b2)));
        Print(Word(thread+0x14));
        Print(Call(0x7dca30,{t}));Print(CallSSE(0x7de580,{w}));
        Print(Word(w+0xa0));
    }
};
} // namespace firetask
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=firetask::Cases<firetask::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}

#include "unit_types.h"
#include "command_queue.h"
#include "height_map.h"
#include "../cmdnav_fixture.h"

namespace cmdnav {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U active;
extern "C" __attribute__((used)) void __cdecl NavIdle(U u,U base) {
    Require(u==active && base==Word(u+0x880));
    Trace(0xaa);
}
static __attribute__((naked)) void Idle() {
    asm volatile("pushl 4(%esp)\n\tpushl %edi\n\tcall _NavIdle\n\taddl $8,%esp\n\tret $4");
}
static U __cdecl Simulation(U p) { Require(p==Word(active+0x1ac)); return p; }

struct Agent {
    U* vt;
    static void __thiscall Abort(Agent*,bool flag) { Trace(0x80+flag); }
    static void __thiscall Speed(Agent*,bool flag) { Trace(0x90+flag); }
    Agent() {
        static U methods[11]{};
        methods[8]=P(reinterpret_cast<void*>(Abort));
        methods[10]=P(reinterpret_cast<void*>(Speed));
        vt=methods;
    }
};
struct Attacker {
    U* vt;
    static void __thiscall Target(Attacker*,const U* t) {
        for (unsigned i=0;i<6;++i) Require(!t[i]);
        Require(t[6]==~0u && (t[7]&255)==0);
        Trace(0x60);
    }
    Attacker() {
        static U methods[10]{};
        methods[9]=P(reinterpret_cast<void*>(Target));
        vt=methods;
    }
};
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},bits[3]{};
    static U __thiscall Lookup(Rules* r,const char* name) {
        LookupEvent(name);
        return P(r->category);
    }
    explicit Rules(U mask) : vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[2]=1;
        category[4]=P(bits); category[5]=P(bits+3);
        for (auto& w:bits) w=mask;
    }
};

struct Original {
    unit32::Unit owner,other;
    U u=owner.Obj();
    Rules rules;
    Agent nav;
    Attacker attack;
    cmdlist32::Command cmd[2];
    cmdqueue32::Queue queue{u};
    terrain32::Map heights{8,8};
    U map[0x1540/4]{P(&heights)},sim[0x8e0/4]{},lua[8]{},bp[0x300/4]{};
    static void Init() {
        unit32::Register();
        Call(0x1069950);Call(0x1069ef0);
        auto* type=reinterpret_cast<reftest::Type*>(bvser32::Lookup(0x1539c60));
        bool found=false;
        for (auto* s=type->first;s!=type->end;++s) if (!std::strcmp(s->name,"Air"))
            for (auto* f=s->type->first;f!=s->type->end;++f) if (!std::strcmp(f->name,"CanFly"))
                found=s->offset+f->offset==0x2d6;
        Require(found);
        Call(0xb661b0);
        HookJump(0x91f130,reinterpret_cast<void*>(Idle));
        HookJump(0xecd710,reinterpret_cast<void*>(Simulation));
    }
    static bool Capability(U caps,int type) { return Call(0x7fcf20,{caps,U(type)})&255; }
    explicit Original(const Data& d) : rules(d.mask) {
        active=u;
        Samples(heights.Data());
        map[0x1534/4]=d.water;
        std::memcpy(map+0x1538/4,&d.level,4);
        lua[7]=P(sim);
        sim[0x8dc/4]=P(lua);
        sim[0x8cc/4]=P(&rules);
        sim[0x8d0/4]=P(map);
        Word(u+0x1ac)=P(sim);
        Word(P(bp)+0x5c)=d.ordinal;
        Byte(P(bp)+0x2d6)=d.fly;
        std::memcpy(reinterpret_cast<void*>(u+0x318),&d.flags,8);
        Byte(u+0x18c)=d.built;
        Byte(u+0x18d)=d.dead;
        Byte(u+0x1a9)=d.destroyed;
        Word(u+0x848)=d.attacker?P(&attack):0;
        Word(u+0x858)=d.navigator?P(&nav):0;
        Word(u+0x880)=d.skirmish?P(this):0;
        Word(u+0x890)=d.other==2?other.Obj()+4:d.other?u+4:0;
        Word(u+0x358)=d.movement;
        Word(u+0x75c)=d.queue?P(&queue):0;
        Word(cmd[0].Addr()+0x98)=d.first;
        Word(cmd[1].Addr()+0x98)=d.second;
        if (d.linked) {
            Word(cmd[1].Addr()+0x154)=P(cmd);
            Word(cmd[1].Addr()+0x158)=P(cmd)+8;
        }
        Word(cmd[0].Addr()+0x124)=2;
        std::memcpy(reinterpret_cast<void*>(cmd[0].Addr()+0x130),&d.x,4);
        std::memcpy(reinterpret_cast<void*>(cmd[0].Addr()+0x138),&d.z,4);
        for (U j=0;j<d.count;++j) {
            U link[2]{};
            Call(0x630af0,{P(link),cmd[j].Addr()});
            Call(0x7f5770,{P(link)},{P(&queue.values)});
            Call(0x630a90,{0,P(link)});
        }
    }
    void CheckAll(const Data& d) {
        reftest::Text name;
        name.assign(d.name,std::strlen(d.name));
        Trace(Call(0x761d90,{P(&name),owner.Entity()})&255);
        Word(u+0x19c)=P(bp);
        Trace(Call(0x761d90,{P(&name),owner.Entity()})&255);
        Call(0x79a620,{u});
        Call(0x7a0c90,{0,0,0,0,u});
        Trace(Call(0x6d3e60,{u},{cmd[0].Addr()})&255);
        U task[12]{};
        task[7]=u;
        Trace(Call(0x6d5e10,{0,0,0,0,0,P(task)}));
        Trace(task[11]);
        Trace(Byte(u+0x18e));
        queue.Reset();
    }
};
} // namespace cmdnav

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdnav::Cases<cmdnav::Original>(argc,argv);
}

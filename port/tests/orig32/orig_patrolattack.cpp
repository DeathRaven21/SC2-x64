#include "command_build.h"
#include "../patrolattack_fixture.h"

namespace patrolattack {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U parent,selected;
static void __cdecl Attack(U task,const U* target,bool flag) {
    Check(!flag && task==parent && target[0]==1 && target[1]);selected=target[1]-4;
}
struct Rules {
    U* vt;
    U methods[51]{},category[8]{};
    static U __thiscall Lookup(Rules* r,const char*) { return P(r->category); }
    Rules() : vt(methods) { methods[50]=P(reinterpret_cast<void*>(Lookup)); }
};
struct Navigator {
    U* vt;
    bool moving=false;
    static bool __thiscall Set(Navigator*,const U*,bool) { Show(707);return false; }
    static void __thiscall Moving(Navigator* nav,bool value) { nav->moving=value;Show(0x300+value); }
    static bool __thiscall IsMoving(Navigator* nav) { Show(0x704);return nav->moving; }
    Navigator() {
        static U slots[19]{};
        slots[4]=P(reinterpret_cast<void*>(Set));
        slots[17]=P(reinterpret_cast<void*>(Moving));slots[18]=P(reinterpret_cast<void*>(IsMoving));
        vt=slots;
    }
};
struct Attacker {
    U* vt;
    U weapons[3][0x110/4]{},bps[3][0x128/4]{},desired[8]{},entities[4]{},choice=0;
    U Index(U e) const {
        if (!e) return ~0u;
        for (U i=0;i<4;++i) if (e==entities[i]) return i;
        std::abort();
    }
    void Print(U* list) const {
        Show((list[2]-list[0])/8);
        for (U p=list[0];p!=list[1];p+=8) Show(Index(Word(p)-4));
    }
    static U __thiscall Count(Attacker*) { Show(0xab);return 3; }
    static U __thiscall At(Attacker* a,U i) { Check(i<3);Show(0xc0+i);return P(a->weapons[i]); }
    static U __thiscall Current(Attacker* a) { Show(0xdd);return P(a->desired); }
    static U __thiscall Choose(Attacker* a,U weapon,U* list,float radius,bool flag) {
        U i=(weapon-P(a->weapons))/0x110;
        Check(i<3 && !flag);Show(0x100+i);Show(Bits(radius));a->Print(list);
        return i==a->choice?a->entities[i]:0;
    }
    explicit Attacker(const Data& d) : choice(d.choice) {
        static U slots[15]{};
        slots[6]=P(reinterpret_cast<void*>(Count));slots[7]=P(reinterpret_cast<void*>(At));
        slots[10]=P(reinterpret_cast<void*>(Current));slots[14]=P(reinterpret_cast<void*>(Choose));
        vt=slots;
        for (U i=0;i<3;++i) {
            weapons[i][0x48/4]=P(bps[i]);
            Byte(P(weapons[i])+0x10c)=(d.enabled>>i)&1;
            Byte(P(bps[i])+0x124)=(d.allowed>>i)&1;
        }
    }
};
struct Original {
    unit32::Unit unit,friendUnit;
    unit32::Entity targets[4];
    cmdlist32::Command command;
    U owner=unit.Obj(),ally=friendUnit.Obj(),cmd=command.Addr();
    Rules rules;
    Navigator nav;
    Attacker attacker;
    U sim[0x9d0/4]{},bp[0x300/4]{},taskWords[0xe8/4]{},task=P(taskWords);
    U spheres[4][8]{},cache[2*100]{},queue[11]{},front[2]{cmd+4,0},members[2]{owner+8,ally+8};
    static void Init() {
        cmdbuild32::Register();Call(0x10677f0);
        HookJump(0x6bc2b0,reinterpret_cast<void*>(Attack));
    }
    static void Finish() { cmdbuild32::Finish(); }
    explicit Original(const Data& d) : attacker(d) {
        sim[0x8cc/4]=P(&rules);
        Word(owner+0x1ac)=P(sim);
        Word(owner+0x19c)=P(bp);
        bp[0x260/4]=Bits(12);bp[0x25c/4]=Bits(7);
        Word(owner+0x858)=P(&nav);
        Word(owner+0x848)=Word(ally+0x848)=P(&attacker);
        Word(ally+0x318)=d.attack?8:0;
        Word(owner+0x75c)=P(queue);queue[4]=P(front);queue[5]=P(front)+8;
        Word(cmd+0x98)=d.form?20:18;
        Word(cmd+0x100)=P(members);Word(cmd+0x104)=P(members)+(d.companion?8:4);
        Word(owner+0x7a4)=Bits(d.zero?0:4);Word(owner+0xb0)=Bits(4);
        nav.moving=d.moving;
        for (U i=0;i<4;++i) {
            U e=attacker.entities[i]=targets[i].Obj();
            Word(e+0x1a4)=P(sim);Word(e+0x194)=P(bp);Word(e+0xa8)=Bits(d.x);
            float sphere[]{i==3?20.f:1.f,0,0,3},offset[3]{};
            Call(0x531110,{0,P(sphere),P(offset)},{P(spheres[i])});
            if (!d.noShape || i!=2) Word(e+0x1d4)=P(spheres[i]);
        }
        Byte(attacker.entities[0]+0x185)=d.dead;
        Byte(attacker.entities[1]+0x1a1)=d.destroyed;
        attacker.desired[0]=1;attacker.desired[1]=attacker.entities[3]+4;
        Word(owner+0x8c8)=P(cache);Word(owner+0x8cc)=P(cache)+8*d.targets;
        for (U i=0;i<d.targets;++i) if (i%5!=3) cache[2*i]=attacker.entities[i%4]+4;
        Call(0x6ecdd0,{0,0,0,0,task});
        Word(task+0x1c)=owner;Word(task+0x20)=P(sim);Word(task+0x48)=parent=P(this);
        Word(task+0x4c)=cmd;Word(task+0x24)=1;Word(task+0x50)=10;Word(task+0x58)=11;
        Word(task+0x74)=Bits(999);Byte(task+0x78)=d.navigating;
        for (U i=0;i<3;++i) {
            Word(task+0x88+16*i)=Bits(1);Word(task+0xac+4*i)=Bits(4);
        }
    }
    void Vector() {
        U list[44]{},source[16]{};
        Call(0x6ee5f0,{P(list)});
        for (U i=0;i<8;++i) source[2*i]=attacker.entities[(i+1)%4]+4;
        auto insert=[&](U at,U first,U last) {
            Call(0x6ee7a0,{P(list)},{list[0]+8*at,P(source)+8*first,P(source)+8*last});
            attacker.Print(list);
        };
        insert(0,1,8);insert(2,0,2);insert(8,0,6);insert(1,0,8);
        Call(0x6ee8f0,{0,0,0,0,0,P(list)});attacker.Print(list);
        // The other owner releases these weak references from its unwind path.
        for (U n:{0u,1u,3u}) {
            for (U j=0;j<n;++j) insert(0,0,8);
            Call(0x7b4870,{0,0,0,0,0,P(list)});
            Check(list[0]==list[3] && list[1]==list[0] && list[2]==list[0]+8*20);
            attacker.Print(list);
            for (U e:attacker.entities) Check(!Word(e+4));
        }
        for (U e:attacker.entities) Check(!Word(e+4));
    }
    void Acquire() {
        Show(attacker.Index(Call(0x6ed460,{},{task})));
        Show(Word(owner+0x7a4));
        for (U e:attacker.entities) Check(!Word(e+4));
    }
    void Step(float x) {
        selected=0;
        Word(owner+0xb0)=Bits(x);
        Show(Call(0x6ee2c0,{0,task}));
        Show(attacker.Index(selected));Show(Word(owner+0x7a4));Show(Word(task+0x74));
        Show(Byte(task+0x78));Show(Byte(task+0x79));
        for (U e:attacker.entities) Check(!Word(e+4));
    }
    ~Original() { Call(0x6ece60,{},{task}); }
};
} // namespace patrolattack
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return patrolattack::Cases<patrolattack::Original>(argc,argv);
}

#include "command_build.h"
#include "unit_weapon.h"
#include "../cmdfire_fixture.h"

namespace cmdfire {
using bvser32::Word;
using bvser32::Lookup;
using weaponunit32::Weapon;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U owner,selected,ignoredNull;
static void __cdecl Destination(U u,float* p,const U* rect,bool army,bool reserve) {
    Require(u==owner && !reserve);
    for (int k=0;k<4;++k) Require(!rect[k]);
    Adjust(p[0],p[1],p[2],army);
}
static void __stdcall Event(U self,const char* name) {
    Require(self==owner+8 && !std::strcmp(name,"OnNukeLaunched"));
    Show(0x300);
}
extern "C" __attribute__((used)) void __cdecl FireTarget(U weapon,U* target) {
    if (!weapon) { ++ignoredNull;return; }
    Require(weapon==selected);
    Show(0x500+target[0]);
    Show(target[3]);Show(target[4]);Show(target[5]);
}
static __attribute__((naked)) void Target() {
    asm volatile("pushl %eax\n\tpushl %edi\n\tcall _FireTarget\n\taddl $8,%esp\n\tret");
}
static void __stdcall Fire(U weapon) { Require(weapon==selected); Show(0x700); }

struct Attacker {
    U* vt;
    Weapon weapon[3];
    U bp[3][0x140/4]{};
    static U __thiscall Count(Attacker*) { Show(0x200);return 4; }
    static U __thiscall Get(Attacker* self,U i) {
        Show(0x210+i);
        return i?self->weapon[i-1].Obj():0;
    }
    explicit Attacker(const Data& d) {
        static U table[8]{};
        table[6]=P(reinterpret_cast<void*>(Count));
        table[7]=P(reinterpret_cast<void*>(Get));
        vt=table;
        for (int i=0;i<3;++i) {
            U p=weapon[i].Obj(),b=P(bp[i]);
            Word(p+0x48)=b;
            Word(p+0xc0)=Bits(d.min);Word(p+0xc4)=Bits(d.max);
            Byte(p+0x10c)=d.enabled;
            Byte(b+0x130)=i!=0;
            Byte(b+0x134)=i==0 || (i==2 && d.match);
            Byte(b+0x135)=i==1;
            Byte(b+0x139)=d.ammo;
        }
    }
};
struct Silo {
    U* vt;
    int count=0;
    static int __thiscall Ammo(Silo* self,int slot) { Show(0x100+slot);return self->count; }
    Silo() {
        static U table[6]{};
        table[5]=P(reinterpret_cast<void*>(Ammo));
        vt=table;
    }
};
struct Navigator {
    U* vt;
    int status;
    static int __thiscall Status(Navigator* self) { Show(0x800);return self->status; }
    static void __thiscall Abort(Navigator*,bool stop) { Show(0x810+stop); }
    static bool __thiscall Goal(Navigator*,const int* value,bool option) {
        Require(!option);TraceGoal(value);return true;
    }
    explicit Navigator(int st) : status(st) {
        static U table[16]{};
        table[4]=P(reinterpret_cast<void*>(Goal));
        table[8]=P(reinterpret_cast<void*>(Abort));
        table[15]=P(reinterpret_cast<void*>(Status));
        vt=table;
    }
};
struct Original {
    unit32::Unit unit;
    unit32::Entity ref;
    Attacker attacker;
    Navigator nav;
    Silo silo;
    U bp[0x100/4]{},army[0x198/4]{0x137c9bc},sim[0x930/4]{};
    command32::Task parent{};
    U target[8]{2},task=0;
    static void Init() {
        cmdbuild32::Register();
        weaponunit32::Register();
        auto type=Lookup(0x1545264);
        Require(type==0x18e1aa8 && Word(type+8)==0x1a0);
        Weapon w;
        U ref[2]{};
        Require(Call(0x7dc490,{0,w.Obj()+16})==type);
        Require(Call(0x7dc4b0,{0,w.Obj()+16},{P(ref)})==P(ref));
        Require(ref[0]==w.Obj() && ref[1]==type);
        Require(!std::strcmp(reinterpret_cast<const char*>(Call(0x7dcf30)), "UnitWeapon"));
        HookJump(0x701f40,reinterpret_cast<void*>(Destination));
        HookJump(0x6381f0,reinterpret_cast<void*>(Event));
        HookJump(0x7df390,reinterpret_cast<void*>(Target));
        HookJump(0x7df600,reinterpret_cast<void*>(Fire));
    }
    static void Finish() {
        bptest::ReleaseType(Lookup(0x1545264));
        cmdbuild32::Finish();
    }
    explicit Original(const Data& d) : attacker(d),nav(d.status) {
        owner=unit.Obj();
        ignoredNull=0;
        for (auto& w:attacker.weapon) Word(w.Obj()+0x54)=owner;
        Word(owner+0x19c)=P(bp);
        Word(owner+0x1ac)=P(sim);
        Word(owner+0x1b0)=P(army);
        Word(owner+0x758)=d.motion ? owner:0;
        Word(owner+0x848)=d.attack ? P(&attacker):0;
        Word(owner+0x858)=d.nav ? P(&nav):0;
        Word(owner+0x860)=d.silo ? P(&silo):0;
        Byte(owner+0x18f)=d.alt;
        Byte(P(army)+0x194)=d.army;
        bp[0xdc/4]=0x402;bp[0xec/4]=0x303;
        Word(owner+0xb0)=Bits(3);Word(owner+0xb4)=Bits(2);Word(owner+0xb8)=Bits(-1);
        parent.unit=owner;
        parent.sim=P(sim);
        parent.result=3;
    }
    void AmmoCheck(U i) {
        auto p=attacker.weapon[1].Obj();
        Byte(P(attacker.bp[1])+0x135)=i&1;
        silo.count=int(i%3)-1;
        Show(Call(0x7de770,{0,p})&255);
    }
    void Create(const Data& d) {
        target[3]=Bits(3+d.x);target[4]=Bits(2+d.y);target[5]=Bits(-1+d.z);
        target[6]=7;target[7]=1;
        Call(0x664000,{P(target+1),ref.Obj()});
        task=Call(0x6d63c0,{},{P(&parent),P(target)});
        selected=Word(task+0x54);
        Require(Word(task)==0x13698b8 && Word(task+0x30)==P(&parent));
        Require(Word(task+0x28)==P(&parent.result) && !parent.result);
        Require(Word(ref.Obj()+4)==task+0x38 && Word(task+0x3c)==P(target+1));
        Require(!selected || selected==attacker.weapon[2].Obj());
        Show(Word(task+0x58)); Show(Word(task+0x4c)); Show(Byte(task+0x50));
        Show(selected!=0);
    }
    void Step(int state,int count,bool busy) {
        Word(task+0x24)=state;
        Word(owner+0x318)=busy?0x2001:1;
        silo.count=count;
        Show(Call(0x6d65b0,{0,task}));
        Show(Word(task+0x24));Show(parent.result);
    }
    void Destroy() {
        Call(0x6d6470,{0,task},{1});
        Show(Word(owner+0x318));
        Require(ignoredNull==U(!selected));
        Require(Word(ref.Obj()+4)==P(target+1));
        Call(0x630a90,{0,P(target+1)});
        Require(!Word(ref.Obj()+4));
    }
};
} // namespace cmdfire
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdfire::Cases<cmdfire::Original>(argc,argv);
}

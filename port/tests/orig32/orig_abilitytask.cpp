#include "ability_runtime.h"
#include "entity_catch.h"
#include "command_build.h"
#include "script_task.h"
#include "../ability_task_fixture.h"

namespace abilitytask {
using modifiers::Byte;
using modifiers::Word;
using modifiers::Literal;
struct Attacker {
    U* table;
    U weapons[2][0x110/4]{},bp[2][0x30c/4]{},primary=0;
    static U __thiscall Get(Attacker* a) { Show(0xa0);return a->primary; }
    static void __thiscall Set(Attacker* a,U w) { Show(0xb0);a->primary=w; }
    static U __thiscall Lookup(Attacker* a,const reftest::Text* label) {
        std::string s(reftest::Data(*label),label->size);
        std::printf("(%s)",s.c_str());
        return s=="main"?P(a->weapons[0]):s=="aux"?P(a->weapons[1]):0;
    }
    static void __thiscall Toggle(Attacker*,bool v) { Show(0xe0+U(v)); }
    static void __cdecl Invoke(U parent,U target,U weapon) {
        auto* a=reinterpret_cast<Attacker*>(Word(Word(parent+0x1c)+0x848));
        Check(Word(parent)==0x1368b44 && target==parent+0x38);
        Attack(Word(target),Word(target+12),Word(target+16),Word(target+20),
               weapon==P(a->weapons[1])?2:weapon?1:0);
    }
    Attacker() {
        static U methods[39]{};
        methods[8]=P(reinterpret_cast<void*>(Lookup));methods[17]=P(reinterpret_cast<void*>(Get));
        methods[18]=P(reinterpret_cast<void*>(Set));methods[38]=P(reinterpret_cast<void*>(Toggle));
        table=methods;
        for (U j=0;j<2;++j) {
            Literal(P(bp+j)+0x2e8,j?"aux":"main");Word(P(weapons+j)+0xa4)=P(bp+j);
        }
    }
};
struct Effects {
    U* table;
    U effect[2][2]{},count=0,owner=0;
    static U __thiscall Emit(Effects* a,U unit,int bone,const char* emitter,int army,bool flag) {
        Check(unit==a->owner && bone==-2 && army==-1 && flag && a->count<2);
        std::printf("{%s}",emitter);
        return P(a->effect[a->count++]);
    }
    static void __thiscall Destroy(Effects* a,U effect) {
        Show(0xe5);Check(effect==P(a->effect) && Word(effect+4));
        U link=Word(effect+4);Word(link)=0;Word(effect+4)=0;
    }
    Effects() {
        static U methods[16]{};
        methods[3]=P(reinterpret_cast<void*>(Emit));methods[15]=P(reinterpret_cast<void*>(Destroy));
        table=methods;
    }
};
struct Original {
    script32::State vm;
    modifiers::Army army;
    unit32::Unit unit;
    Attacker attack;
    Effects effects;
    U u=unit.Obj(),sim=P(army.sim),bp[0x400/4]{},b=P(bp),cmd[0x180/4]{},c=P(cmd);
    U desc[16]{},agent[64]{},a=P(agent),stage[5]{},thread[7]{};
    U info[14]{},condition[8]{1},names[3][7]{},fx[10]{},path[7]{},key[7]{},p=0;
    command32::Task parent{};
    cmdqueue32::Queue queue{u};
    explicit Original(const Data& d) {
        U blank[0xac/4]{};
        Call(0x6b0270,{},{P(blank)});
        Check(blank[0]==0x1368b44 && blank[0x38/4]==1 && !blank[0x30/4] && blank[0x50/4]==~0u);
        // Supply a live owner with no slots for the unconditional lookup in the x86 destructor.
        blank[0x1c/4]=u;
        Call(0x6b0350,{0,P(blank)},{0});
        Call(0x4fb060,{},{unit.Entity()});unit32::SetupEntity(unit.Entity(),true);
        Check(!vm.Run(d.Script().c_str()));scripttask32::Attach(vm,unit.Entity(),"actor");
        Call(0x46f8c0,{},{vm.Get(),P("data")});
        Call(0x46f450,{0,c+0x168},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Word(sim+0x8dc)=P(vm.wrapper);Word(sim+0x8c8)=P(&effects);effects.owner=unit.Entity();
        Word(u+0x1ac)=sim;Word(u+0x1b0)=P(&army);Word(u+0x848)=P(&attack);
        Word(u+0x75c)=P(&queue);queue.dirty=false;
        attack.primary=d.primary?P(attack.weapons):0;
        Word(u+0x768)=d.agent?a:0;Word(a+8)=P(desc);
        Byte(P(desc)+4)=d.prior;Byte(a+0x21)=0x22;Word(a+0x3c)=Bits(4.f);
        Word(u+0x35c)=d.air?5:1;Word(u+0x738)=d.caps;
        Word(u+0x318)=d.flags[8];Word(u+0x31c)=d.flags[9];
        Word(u+0x5b8)=P(info);Word(u+0x5bc)=P(info+14);
        info[0]=0x1361d10;info[1]=b;info[2]=info[3]=~0u;info[5]=1;
        Literal(b+0x64,"alpha");Literal(b+8,"other-base-name");
        Literal(b+0x2e8,"Launch");Literal(b+0x304,d.module?"mod.lua":"");
        Literal(b+0x270,d.replace?"aux":"");Literal(b+0x254,"aux");
        Word(b+0x2a4)=d.mode;Word(b+0x2b0)=Bits(d.cooldown);Word(b+0x2b4)=Bits(d.duration);
        Word(b+0x2b8)=Bits(d.range);Byte(b+0x2c0)=d.coolAfter;Byte(b+0x2c1)=d.interrupt;
        Byte(b+0x2c3)=d.remove;Byte(b+0x2c4)=d.uiActivate;Byte(b+0x2c5)=d.uiDeactivate;
        Byte(b+0xd4)=d.disableAttack;Byte(b+0xd5)=d.enableAttack;Byte(b+0xd6)=d.ignore;
        Byte(b+0x28c)=d.attack;Byte(b+0x2a0)=d.restoreCaps;Byte(b+0x2a1)=d.clear;
        Word(b+0x144)=d.start;Byte(b+0x148)=d.restorePush;
        for (U j=0;j<8;++j) Word(b+0x2c8+4*j)=d.flags[j];
        for (U j=0;j<4;++j) Word(b+0x290+4*j)=d.flags[3+j];
        Word(b+0xc8)=P(condition);Word(b+0xcc)=P(condition)+(d.require?32:0);
        Word(b+0x18c)=Bits(1.f);Literal(b+0x194,"Mass");
        Word(b+0x1d0)=Bits(2.f);Literal(b+0x1f0,"Energy");
        army.economy[15]=Bits(float(d.source));
        for (U j=0;j<3;++j) Literal(P(names+j),buffs[j]);
        Word(b+0x114)=P(names);Word(b+0x118)=P(names+d.count);
        Literal(P(key),"ALPHA");
        if (d.change) {
            Word(b+0x94)=P(key);Word(b+0x98)=P(key+7);
            Byte(b+0xc0)=1;
        }
        if (d.emit) {
            Literal(P(path),"emitter");fx[0]=Bits(1);fx[6]=P(path);fx[7]=P(path+7);fx[9]=1;
            Word(b+0x124)=Word(b+0x134)=P(fx);Word(b+0x128)=Word(b+0x138)=P(fx+10);
        }
        Byte(b+0x140)=d.save;
        Word(c+0x124)=2;Word(c+0x130)=Bits(3);Word(c+0x134)=Bits(4);
        Word(c+0x138)=Bits(0);Word(c+0x13c)=~0u;
        Call(0x408d00,{P(stage)});
        Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),u,sim,0});
        if (d.id==3) {
            // Verify a slot-only miss without running the original invalid blueprint path.
            U emptyCmd[0x180/4]{},emptyData=P(emptyCmd)+0x168;
            Check(!vm.Run("slot=setmetatable({AbilitySlot='other'},{__index={AbilityId='alpha'}})"));
            Call(0x46f8c0,{},{vm.Get(),P("slot")});
            Call(0x46f450,{0,emptyData},{P(vm.wrapper),U(-1)});
            Call(0x426690,{},{vm.Get(),1});
            Literal(P(info)+0x18,"other");
            U missing=Call(0x6b2ea0,{},{0,u,sim,P(emptyCmd)});
            Check(!Word(missing+0x30) && Word(missing+0x24)==2);
            Word(u+0x5bc)=P(info);
            Call(0x6b0350,{0,missing},{1});
            Word(u+0x5bc)=P(info+14);
            Call(0x41f710,{0,emptyData});
        }
        Tick(d.tick);
        if (d.id==3) {
            Word(c+0x98)=45;Word(u+0x738)|=0x4000000;
            p=Call(0x6d3f30,{},{d.root?0:P(&parent),u,c});
        } else p=Call(0x6b2ea0,{},{d.root?0:P(&parent),u,sim,c});
        Check(p!=0);
        Check(Word(p)==0x1368b44 && Word(p+0x30)==b && Word(p+0x34)==c && !Word(p+0x28));
        Check(d.root?!Word(p+12):thread[4]==p);
    }
    void Tick(U tick) { Word(sim+0x920)=tick; }
    U Phase() const { return Word(p+0x24); }
    int Step() {
        int result=int(Call(0x6b0840,{0,p}));
        Show(result);
        if (Word(p+12) && thread[4]!=p) {
            U child=thread[4];
            Check(Word(child)==0x1369d9c && Word(child+0x54)==p);
            Show(Word(child+0x58));Show(Word(child+0x5c));Show(Word(child+0x70));
            Call(Word(Word(child)),{0,child},{1});
            Check(thread[4]==p);
        }
        State();
        return result;
    }
    void State() {
        for (U j=2;j<6;++j) Show(info[j]);
        Show(info[13]!=0);Show(Word(u+0x318));Show(Word(u+0x31c));Show(Word(u+0x738));
        Show(Byte(u+0x18e));Show(army.economy[15]);Show(army.economy[2]);
        Show(Byte(a+0x21));Show(Word(a+0x3c));Show(Byte(P(desc)+4));
        Show(queue.dirty);Show(attack.primary==P(attack.weapons[1])?2:attack.primary?1:0);
        if (p) {
            Show(Phase());Show(Word(p+0x68));Show(Byte(p+0xa8));
            Show((Word(p+0x60)-Word(p+0x5c))/8);Show((Word(p+0x74)-Word(p+0x70))/32);
        }
    }
    void Drop() {
        Call(0x6b0350,{0,p},{1});p=0;State();
        Check(!effects.effect[0][1] && !effects.effect[1][1] && !vm.Top());
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        Call(0x41f710,{0,c+0x168});
        parent.Drop();Call(0x408570,{},{P(thread)});
        Call(0x4fb400,{},{unit.Entity()});
    }
};
} // namespace abilitytask
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    entitycatch32::CheckHandler(0x1451894,0x6b67d4,0x6b679c);
    entitycatch32::CheckHandler(0x1451824,0x6b6b34,0x6b6afd);
    entitycatch32::CheckHandler(0x14517b4,0x6b6d94,0x6b6d5c);
    script32::Runtime runtime;
    cmdbuild32::Register();
    econ32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0xb661b0}) Call(f);
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    HookJump(0x6bc2b0,reinterpret_cast<void*>(abilitytask::Attacker::Invoke));
    int result=abilitytask::Cases<abilitytask::Original>(argc,argv);
    for (unsigned f:{0x10a45a0,0x10a4570,0x10a4510,0x10a44e0,0x10a4480,0x10a4450,0x10a4440,
                     0x109bca0,0x109bc40}) Call(f);
    cmdbuild32::Finish();
    return result;
}

#include "unit_types.h"
#include "weapon.h"
#include "unit_runtime.h"
#include "command_list.h"
#include "script_task.h"
#include "../cmdcost_fixture.h"

namespace cmdcost {
using namespace bvser32;
static void VerifyField(U descriptor,const char* section,const char* name,int offset) {
    auto* type=reinterpret_cast<reftest::Type*>(Lookup(descriptor));
    for (auto* s=type->first;s!=type->end;++s) if (std::strcmp(s->name,section)==0) {
        for (auto* f=s->type->first;f!=s->type->end;++f) if (std::strcmp(f->name,name)==0) {
            Check(s->offset+f->offset==offset);
            return;
        }
    }
    Check(false);
}
struct Silo {
    U* table;
    U mode=0,weapon[19]{},bp[38]{};
    static bool __thiscall Full(Silo* self,int slot) {
        Show(0xf00+slot);
        return self->mode==1;
    }
    static U __thiscall Weapon(Silo* self,int slot) {
        Show(0xa00+slot);
        return self->mode==2 ? 0:P(self->weapon);
    }
    Silo() {
        static U methods[12]{};
        methods[3]=P(reinterpret_cast<void*>(Full));
        methods[11]=P(reinterpret_cast<void*>(Weapon));
        table=methods;
        weapon[18]=P(bp);
    }
};
struct Army {
    U* table;
    U stats[11]{},brain[62]{},economy[33]{},sim[0x940/4]{},armies[1];
    static U __thiscall GetStats(Army* a) { return P(a->stats); }
    static U __thiscall GetBrain(Army* a) { Show(0xb0); return P(a->brain); }
    static U __thiscall GetEconomy(Army* a) { Show(0xe0); return P(a->economy); }
    static void __stdcall Record(U expected,const U* values,U unit) {
        Check(expected==unit);
        Show(0xc0);
        for (int i=0;i<3;++i) Show(values[i]);
    }
    Army() {
        static U methods[22]{};
        methods[7]=P(reinterpret_cast<void*>(GetBrain));
        methods[9]=P(reinterpret_cast<void*>(GetEconomy));
        methods[21]=P(reinterpret_cast<void*>(GetStats));
        table=methods;
        armies[0]=P(this);
        sim[0x938/4]=P(armies);sim[0x93c/4]=P(armies+1);
        economy[0]=P(sim);
        Check(Call(0x80ae40,{},{P(stats),0})==P(stats));
    }
    ~Army() {
        Call(0x8119a0,{0,0,0,0,P(stats)+0x20});
        Call(0x80af00,{P(stats)+0x14});
        Call(0x80aed0,{0,0,0,0,P(stats)});
    }
};
struct Original {
    script32::State vm;
    Army army;
    Silo silo;
    unit32::Unit unit;
    cmdlist32::Command cmd;
    U builder[0x900/4]{0x135aef0},target[0x900/4]{0x135aef0},generic[0x198/4]{};
    U mask[2]{0,1u<<13};
    U u=unit.Obj(),c=P(&cmd);
    Original() {
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        blueprint32::Run(vm,pauseScript);
        Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
        scripttask32::Attach(vm,u+8,"actor");
        generic[0]=0x1351ed0;
        target[0x5c/4]=45;
        Word(u+0x19c)=P(builder);
        Word(u+0x1b0)=P(&army);
        builder[(0x3a8+0x10)/4]=P(mask);
        builder[(0x3a8+0x14)/4]=P(mask+2);
    }
    ~Original() { Call(0x4fb400,{},{u+8}); }
    void Nulls() {
        Check(!(Call(0x7f4a00,{0,0,0,0,0,u},{1})&255));
        Check(!(Call(0x7f4a00,{0,c,0,0,0,0},{1})&255));
        Call(0x7f4e40,{0,0,0,0,u});
        Call(0x7f4e40,{c,0,0,0,0});
    }
    void Prepare(const Sample& s) {
        builder[0x660/4]=Bits(s.move);
        builder[(0x3a8+8)/4]=s.excluded ? 0:8;
        target[0x520/4]=Bits(s.energy);
        target[0x524/4]=Bits(s.mass);
        Word(u+0x690+0x84)=Bits(s.energyScale);
        Word(u+0x690+0x88)=Bits(s.massScale);
        *reinterpret_cast<unsigned char*>(u+0x365)=s.blocked;
        Word(u+0x860)=s.silo?P(&silo):0;
        silo.mode=s.silo;
        silo.bp[0x90/4]=Bits(s.energy);silo.bp[0x94/4]=Bits(s.mass);
        army.economy[0x38/4]=Bits(s.storedEnergy);
        army.economy[0x3c/4]=Bits(s.storedMass);
        army.economy[0x40/4]=Bits(17.0f);
        army.brain[0xd4/4]=s.callback?u:0;
        Word(c+0x5c)=s.target==2?P(target):s.target?P(generic):0;
        Word(c+0x98)=s.type;
        Word(c+0xe0)=U(s.total);Word(c+0xe4)=U(s.remaining);
        Word(c+0xe8)=Bits(7.25f);Word(c+0xec)=Bits(4.5f);
        Word(c+0x148)=s.charged?0x1000000:0;
    }
    U Admit(int n) { return Call(0x7f4a00,{0,c,0,0,0,u},{U(n)})&255; }
    void Pay(int n) { Call(0x7f4c10,{},{u,c,U(n)}); }
    void Refund() { Call(0x7f4e40,{c,0,0,0,u}); }
    void BatchCost(const Batch& d) {
        U queue[7]{},links[Batch::slots][2]{};
        cmdlist32::Command orders[Batch::slots];
        queue[2]=u;queue[4]=P(links);queue[5]=P(links+d.count);
        Word(u+0x738)=d.caps;Word(u+0x73c)=d.toggles;
        auto* flags=reinterpret_cast<unsigned char*>(u);
        flags[0x363]=d.paused;
        flags[0x364]=flags[0x18e]=0;
        for (U j=0;j<d.count;++j) {
            U p=P(orders+j);
            links[j][0]=p+4;
            Word(p+4)=P(links[j]);
            Word(p+0x5c)=d.targets[j]==2?P(target):d.targets[j]?P(generic):0;
            Word(p+0x98)=j%2?9:10;
            Word(p+0xe0)=U(d.amounts[j]);
            Word(p+0xe8)=Bits(d.mass[j]);
            Word(p+0xec)=Bits(d.energy[j]);
        }
        for (int pass=0;pass<2;++pass) {
            std::putchar('/');
            Show(Call(0x7fb880,{},{P(queue),u})&255);
            Show(flags[0x363]);Show(flags[0x364]);Show(flags[0x18e]);
            Call(0x46f8c0,{},{vm.Get(),P("pauses")});
            Show(U(std::atoi(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})))));
            Call(0x426690,{},{vm.Get(),1});
            for (U j=0;j<d.count;++j) {
                U p=P(orders+j);
                Show(Word(p+0xe8));Show(Word(p+0xec));Show(Word(p+0x148));
            }
        }
        Check(!vm.Top());
    }
    void Trace() {
        Show(Word(c+0xe8)); Show(Word(c+0xec)); Show(Word(c+0x148));
        for (int i=0;i<3;++i) Show(army.economy[14+i]);
        for (auto* key:keys) {
            U p=Call(0x64f9a0,{},{P(army.stats),P(key),0});
            Show(p?Word(p+0x24):0);
        }
    }
};
} // namespace cmdcost

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();bvser32::Redirect();
    for (unsigned f:{0xb5ec70,0x409980,0x409ab0,0x653f00,0x65b6d0,0x4fbff0,0x7f6240}) Call(f);
    unit32::Register();
    Call(0x1069950);
    Call(0x1069ef0);
    weapon32::RegisterWeapon();
    cmdcost::VerifyField(0x1539c60,"Economy","EnergyValue",0x520);
    cmdcost::VerifyField(0x1539c60,"Economy","MassValue",0x524);
    cmdcost::VerifyField(0x1539c60,"General","MoveEnergyCost",0x660);
    cmdcost::VerifyField(weapon32::Descriptor,"Ammo","EnergyCost",0x90);
    cmdcost::VerifyField(weapon32::Descriptor,"Ammo","MassCost",0x94);
    for (unsigned f:{0x1066240,0x10662a0,0x10662b0,0x107a100,0xb661b0}) Call(f);
    HookJump(0x965fc0,reinterpret_cast<void*>(cmdcost::Army::Record));
    int result=cmdcost::Cases<cmdcost::Original>(argc>1?std::atoi(argv[1]):1024);
    for (unsigned f:{0x10ae3c0,0x109bca0,0x109bc40,0x109bbb0}) Call(f);
    return result;
}

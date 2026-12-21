#include "cmdr_host.h"
#include "unit_weapon.h"
#include "../anti_silo_fixture.h"

namespace antiSilo {
using namespace platoon32;
struct Driver : cmdr::Original {
    skirmres::Original local;
    U silo[0x40/4]{},bp[0x150/4]{};
    weaponunit32::Weapon weapon;
    Case c;
    explicit Driver(Case t) : cmdr::Original(cmdr::Scenario{4}),c(t) {
        base[0x44/4]=local.m;
        for (U r:{0,1}) local.Credit(t.Local(r),8,r);
        Word(actor+0x18c)=0;Word(actor+0x880)=t.Base()?P(base):0;
        Word(actor+0x738)=t.Allowed()?~0u:0;
        bp[0x8c/4]=Bits(t.Seconds());
        bp[0x90/4]=Bits(t.Cost(0));bp[0x94/4]=Bits(t.Cost(1));
        Word(weapon.Obj()+0x48)=P(bp);Word(weapon.Obj()+0x10c)=1;
        Check(Call(0x68de30,{},{P(silo)})==P(silo));
        silo[1]=actor;
        silo[5]=silo[8]=weapon.Obj();
        silo[6]=t.Full()?2:0;
        silo[7]=silo[10]=2;
        Word(actor+0x860)=t.Silo()?P(silo):0;
        if (t.Busy() || t.Other()) Check(Call(0x68daf0,{0,P(silo)},{t.Busy()?1u:2u})&255);
    }
    void RunCase() {
        Word(root+0x40)=16;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x1385888);
        Value(Word(task+0x40)==actor+4);Value(Word(task+0x48)==weapon.Obj());
        Word(actor+0x18c)=c.Dead()?256:0;
        Value(Call(0x8d4950,{0,task}));Report();
        Close();
        Word(actor+0x860)=0;
        Call(0x68dea0,{0,P(silo)},{0});
    }
};
} // namespace antiSilo

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    int result=antiSilo::Cases<antiSilo::Driver>(argc>1?std::atoi(argv[1]):768);
    porder::Finish();
    return result;
}

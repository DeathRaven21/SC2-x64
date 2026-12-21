#include "command_build.h"
#include "unit_weapon.h"
#include "../siloser_fixture.h"

namespace siloser {
using bvser32::Word;
using bvser32::Lookup;
static U base,stage,info,type,queue,weaponType;
struct Original {
    unit32::Unit unit;
    weaponunit32::Weapon a,b;
    U weapons[3]{0,a.Obj(),b.Obj()};
    static void Init() {
        cmdbuild32::Register();
        weaponunit32::Register();
        for (U f:{0x1067bd0,0x1067bf0,0x106f590,0x106f5b0,0x106f5d0,0x106f610,0x106f630,
                  0x106f670,0x106f690,0x106f6d0,0x106f710,0xb661b0}) Call(f);
        weaponType=Lookup(0x1545264);
        base=bptest::Describe(0x15451d8,4);
        stage=bptest::Describe(0x15451f8,4);
        info=bptest::Describe(0x154521c,12);
        type=bptest::Describe(0x1545240,64);
        queue=bptest::Describe(0x1545288,12);
        Check(Call(0x68ff60)==queue);
        U storage=0;
        Call(0x68ea10,{0,P(&storage)},{P(&storage)});Check(storage==0);
        Call(0x68d320,{0,P(&storage)});
        Check(storage==0x13675dc && Call(0x68d330,{0,P(&storage)},{0})==P(&storage));
        Call(Word(type+0x50),{},{0});
        for (U release:{0x68e4d0,0x68e9f0}) {
            U q[3]{0,Call(0x68e9d0),0},slot=3;
            Call(0x68e570,{P(&slot)},{P(q)});
            Check(q[2]==1);
            Call(release,{P(q)});
            Check(!q[1] && !q[2]);
        }
    }
    static void Finish() {
        for (U t:{queue,type,info,base}) bptest::ReleaseType(t);
        U tmp[30]{};
        Call(0x41f430,{},{P(tmp)});tmp[0]=Word(stage);
        Call(0x68d5c0,{0,P(tmp)},{0});Check(tmp[0]==0x131f4a4);
        for (U f:{0x10a6fb0,0x10a6f80,0x10a6f50,0x10a6f20,0x10a6ec0,0x10a6e90,0x10a6e30,
                  0x10a6e00,0x10a6df0,0x10a6d90,0x109d110,0x109d100}) Call(f);
        cmdbuild32::Finish();
    }
    static U Make(bool direct) {
        U result[6]{0,0,0,0,0,1};
        if (direct) Call(0x68e0e0,{0,0,0,0,P(result)});
        else Call(Word(type+0x18),{},{0,0,0,P(result)});
        Check(result[4]==1 && result[1]==type && result[5]==1);
        U p=result[0],alias[2]{};
        Call(0x68f010,{p,0,0,0,P(alias)});Check(alias[0]==p && alias[1]==type);
        Check(Word(p)==0x13676f0 && !Word(p+4) && !Word(p+0x34) && !Word(p+0x38));
        Check(Word(p+0x3c)==floats::Bits(1));
        for (U q=p+8;q<p+0x2c;q+=4) Check(!Word(q));
        return p;
    }
    template<class Archive> void Roots(Archive& ar,bool reading) {
        cmdlist32::Bind(ar,reading,unit.Obj(),cmdqueue32::unitType);
        cmdlist32::Bind(ar,reading,a.Obj(),weaponType);
        cmdlist32::Bind(ar,reading,b.Obj(),weaponType);
    }
    void Save(FILE* f,U n) {
        U p=Make(n&1);
        Word(p+4)=n&1?unit.Obj():0;
        for (U k=0;k<3;++k) {
            Word(p+8+12*k)=weapons[Owner(n,k)];
            Word(p+12+12*k)=Ammo(n,k);Word(p+16+12*k)=~Ammo(n,k);
        }
        for (U k=0;k<Count(n);++k) {
            U slot=Slot(n,k);
            Call(0x68e570,{P(&slot)},{p+0x2c});
        }
        Word(p+0x38)=n%6-1;Word(p+0x3c)=Increment(n);
        bptest::Lexical(queue,p+0x2c);
        bvser32::Writer ar(f);
        Roots(ar,false);
        if (Mode(n)==0) ar.Write(type,reinterpret_cast<void*>(p));
        else if (Mode(n)==1) Call(Word(type+20),{},{P(&ar),p,0,0});
        else Call(0x68f840,{},{p,P(&ar)});
        U owner[2]{},slot=Slot(n,1);
        Call(0x68ed00,{P(&ar),0,0,0,p+20});
        if (n&1) Call(0x68f660,{p+8,P(owner),0,0,0,P(&ar)});
        else Check(Call(0x68f340,{p+8,P(owner)},{P(&ar)})==P(&ar));
        Check(Call(0x68f0b0,{0,0,0,0,0,P(&ar)},{P(&slot),P(owner)})==P(&ar));
        Call(Word(type+0x50),{},{p});
    }
    void Load(FILE* f,U n) {
        U p=Make(!(n&1)),slot=19;
        Call(0x68e570,{P(&slot)},{p+0x2c});
        bvser32::Reader ar(f);
        Roots(ar,true);
        if (Mode(n)==0) ar.Read(type,reinterpret_cast<void*>(p));
        else if (Mode(n)==1) Call(Word(type+28),{},{P(&ar),p,0,0});
        else Call(0x68f690,{},{p,P(&ar)});
        Check(Word(p+4)==(n&1?unit.Obj():0));
        for (U k=0;k<3;++k) {
            Check(Word(p+8+12*k)==weapons[Owner(n,k)]);
            Check(Word(p+12+12*k)==U(Ammo(n,k)) && Word(p+16+12*k)==U(~Ammo(n,k)));
        }
        U k=0,h=Word(p+0x30);
        for (U t=Word(h);t!=h;t=Word(t)) { Check(k<Count(n));Check(Word(t+8)==U(Slot(n,k++))); }
        Check(k==Count(n) && Word(p+0x34)==k && Word(p+0x38)==n%6-1 && Word(p+0x3c)==Stored(n));
        U owner[2]{},extra[3]{},weapon=0;
        Call(0x68ecb0,{P(extra),P(&ar)});
        Check(extra[0]==Word(p+20) && extra[1]==U(Ammo(n,1)) && extra[2]==U(~Ammo(n,1)));
        Check(Call(0x68f330,{P(owner),P(&ar),0,0,0,P(&weapon)})==P(&ar));
        Check(weapon==Word(p+8));
        ar.Read(Lookup(0x153420c),&slot);
        Check(slot==U(Slot(n,1)));
        Call(Word(type+0x50),{},{p});
    }
};
} // namespace siloser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return siloser::Cases<siloser::Original>(argc,argv,"siloser32.tmp");
}

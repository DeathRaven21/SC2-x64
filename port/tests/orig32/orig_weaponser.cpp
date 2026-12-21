#include "weapon_archive.h"
#include "../weaponser_fixture.h"

namespace weaponser {
using namespace weapona32;
using scripttask32::Stage;
struct Original : World {
    attacker32::Attacker attacker;
    U priorities=Lookup(0x1557050)+0x64,black=Lookup(0x15570f8)+0x64;
    static void Init() {
        RegisterWeapons();
        U type=bptest::Describe(0x1545264,0x1a0);
        Check(type==weaponType && Word(type+24)==0x7e1910 && Word(type+80)==0x7e8820);
        Check(Word(type+28)==0x7e19a0 && Word(type+20)==0x7e19b0);
        Check(Word(Word(type+44)+8)==0);
        Call(0x7e8820,{},{0});
    }
    static void Finish() {
        bptest::ReleaseType(weaponType);
        ReleaseWeapons();
        for (U f:{0x7e1880,0x7e18b0,0x7e6870,0x7e18e0,0x7e19c0,0x7e19f0,0x7e68d0,0x7e1a20}) Call(f);
    }
    template<class A> void Roots(A& a,bool read,Stage& stage) {
        Bind(a,read);
        cmdlist32::Bind(a,read,attacker.Obj(),Lookup(0x1545e44));
        cmdlist32::Bind(a,read,P(&stage),stageType);
    }
    static void Done(Stage& stage,U w,U n) {
        stage.Destroy();
        if (n&1) Call(0x7eb6f0,{0,w+16},{1});
        else Call(0x7e8820,{},{w});
        Check(!taskcounts32::Count(0x7e71b0));
    }
    void Assign(U w,const Sample& s,Stage& stage) {
        Byte(w+4)=s.Has(4);
        Word(w+0x44)=s.Has(0)?P(sim):0;
        Word(w+0x48)=s.Has(1)?P(&bp):0;
        Word(w+0x4c)=s.Has(2)?P(shell):0;
        Word(w+0x50)=s.Has(3)?attacker.Obj():0;
        Word(w+0x54)=s.Has(4)?unit.Obj():0;
        Word(w+0xa4)=s.Has(6)?P(&bp):0;
        Word(w+0xb0)=floats::Bits(s.damage);
        Text(w+0xf0,"Laser");
        Word(w+0x94)=s.slot;Word(w+0x98)=s.bone;
        Byte(w+0x10c)=s.Has(3);Text(w+0x180,s.label);
        Word(w+0x5c)=s.target;
        Call(0x664000,{w+0x60,s.target==1?victim.Obj():0});
        Word(w+0x68)=floats::Bits(-1.25f);Word(w+0x6c)=floats::Bits(2.5f);
        Word(w+0x70)=floats::Bits(s.speed);Word(w+0x74)=s.bone;Byte(w+0x78)=s.Has(1);
        if (s.Has(5)) {
            U t=Word(w+0x58)=NewFireTask();
            Word(t+28)=Word(w+0x54);Word(t+32)=w;Word(t+36)=s.Ticks();
            if (s.Has(6)) {
                U thread=Call(0x408e30,{0,0,0,0,t,P(&stage)},{0});
                Word(thread+20)=s.n%9;
                if (s.Has(7)) Call(0x4087f0,{thread});
            }
        }
        Byte(w+0x10d)=s.Has(4);
        auto add=[](U p,U bit) { Check(reinterpret_cast<category32::Category*>(p)->Add(bit)); };
        if (s.Has(0)) add(w+0x110,s.n%181);
        if (s.Has(1)) add(w+0x138,s.n%112);
        Word(w+0x7c)=s.policy;Word(w+0x90)=floats::Bits(s.randomness);
        Call(0x7e62f0,{0,priorities},{w+0x160,s.priorities});
        for (U i=0;i<s.priorities;++i) add(Word(w+0x164)+i*40,41*i+s.n%29);
        Call(0x7e65b0,{0,black},{w+0x170,s.black});
        for (U i=0;i<s.black;++i) {
            U entry=Word(w+0x174)+12*i;
            Call(0x664000,{entry,i%2?unit.Entity():victim.Obj()});
            Word(entry+8)=s.n-i;
        }
        Word(w+0x9c)=s.misses;Byte(w+0x10e)=s.Has(5);Byte(w+0x10f)=s.Has(7);
        Word(w+0x80)=floats::Bits(.5f);Word(w+0x84)=floats::Bits(-.125f);Word(w+0x88)=floats::Bits(1);
        Word(w+0x8c)=floats::Bits(s.speed);Word(w+0xa0)=s.counter;
    }
    void Verify(U w,const Sample& s,Stage& stage) {
        Check(Byte(w+4)==s.Has(4));
        Check(Word(w+0x44)==(s.Has(0)?P(sim):0));
        Check(Word(w+0x48)==(s.Has(1)?P(&bp):0));
        Check(Word(w+0x4c)==(s.Has(2)?P(shell):0));
        Check(Word(w+0x50)==(s.Has(3)?attacker.Obj():0));
        Check(Word(w+0x54)==(s.Has(4)?unit.Obj():0));
        Check(Word(w+0xa4)==(s.Has(6)?P(&bp):0) && Word(w+0xb0)==floats::Bits(s.damage));
        Check(Text(w+0xf0)=="Laser" && Text(w+0x180)==s.label);
        Check(Word(w+0x94)==U(s.slot) && Word(w+0x98)==U(s.bone));
        Check(Word(w+0x5c)==s.target && Word(w+0x60)==(s.target==1?victim.Obj()+4:0));
        Check(Word(w+0x70)==floats::Bits(s.speed) && Byte(w+0x78)==s.Has(1));
        Check((Word(w+0x168)-Word(w+0x164))/40==s.priorities);
        Check((Word(w+0x178)-Word(w+0x174))/12==s.black);
        for (U i=0;i<s.black;++i) {
            U entry=Word(w+0x174)+12*i;
            Check(Word(entry)==(i%2?unit.Entity():victim.Obj())+4 && Word(entry+8)==s.n-i);
        }
        Check(Word(w+0x7c)==s.policy && Word(w+0x90)==floats::Bits(s.randomness));
        Check(Word(w+0x9c)==U(s.misses) && Word(w+0x8c)==floats::Bits(s.speed) && Word(w+0xa0)==s.counter);
        U t=Word(w+0x58);
        Check(bool(t)==s.Has(5) && taskcounts32::Count(0x7e71b0)==s.Has(5));
        if (t) {
            Check(Word(t+28)==Word(w+0x54) && Word(t+32)==w && Word(t+36)==U(s.Ticks()));
            U thread=Word(t+12);
            Check(bool(thread)==s.Has(6));
            if (thread) {
                Check(Word(thread+12)==P(&stage) && Word(thread+16)==t);
                Check(Word(thread+20)==s.n%9 && Byte(thread+24)==s.Has(7));
            }
        }
    }
    void Save(FILE* f,U n) {
        Sample s(n);
        Stage stage;
        Writer a(f);
        Roots(a,false,stage);
        U w=NewWeapon(n%3),owner[2]{};
        Assign(w,s,stage);
        if (!s.Dynamic()) {
            cmdlist32::Bind(a,false,w,weaponType);
            switch (s.mode) {
            case 0: a.Write(weaponType,reinterpret_cast<void*>(w)); break;
            case 1: Call(0x7e19b0,{},{P(&a),w,0,0}); break;
            case 2: Call(0x7ea7c0,{P(&a)},{w}); break;
            default: Call(s.mode==3?0x7e8860:0x7e97d0,{w},{P(&a)}); break;
            }
        } else {
            U ref[]{w,weaponType};
            if (s.mode==6) Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,P(owner)});
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
        }
        a.Write(stageType,&stage);
        Call(0x7eb1f0,{w+0x50,P(owner),0,0,0,P(&a)});
        U empty=0;
        Call(0x7eb2b0,{P(&empty),P(owner),0,0,0,P(&a)});
        Done(stage,w,n);
    }
    void Load(FILE* f,U n) {
        Sample s(n);
        Stage stage;
        Reader a(f);
        Roots(a,true,stage);
        U w=0,owner[2]{};
        if (!s.Dynamic()) {
            w=NewWeapon(n%3);
            cmdlist32::Bind(a,true,w,weaponType);
            Word(w+0x58)=NewFireTask();
            switch (s.mode) {
            case 0: a.Read(weaponType,reinterpret_cast<void*>(w)); break;
            case 1: Call(0x7e19a0,{},{P(&a),w,0,0}); break;
            case 2: Call(0x7ea480,{P(&a)},{w}); break;
            default: Call(s.mode==3?0x7e8850:0x7e97c0,{w},{P(&a)}); break;
            }
        } else {
            if (s.mode==6) w=Word(Call(0xb66610,{},{P(&a),P(owner)}));
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            Check(Word(info) && (!w || Word(info)==w));
            Word(info+16)=2;w=Word(info);
        }
        a.Read(stageType,&stage);
        Verify(w,s,stage);
        U alias=~0u;
        Call(0x7eb1e0,{P(owner),0,0,0,P(&a),P(&alias)});
        Check(alias==Word(w+0x50));
        U extra=NewFireTask();
        Call(0x7eb280,{0,0,0,0,P(&extra),P(&a)},{P(owner)});
        Check(!extra);
        Done(stage,w,n);
        Check(!Word(unit.Entity()+4) && !Word(victim.Obj()+4));
    }
};
} // namespace weaponser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cmdactionser::Cases<weaponser::Original>(argc,argv,"weaponser32.tmp");
}

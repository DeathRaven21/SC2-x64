#include "command_build.h"
#include "unit_weapon.h"
#include "../cmdactionser_fixture.h"

namespace cmdactionser {
using bvser32::Word;
using bvser32::Lookup;
using cmdlist32::Bind;
static U types[3],weaponType;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static void __cdecl ClearTarget() {}
struct Original {
    unit32::Unit unit,target;
    U raw[0xb70/4]{0x1381b24};
    U sim=P(raw),parent=cmdbuild32::NewChild(),result=0;
    cmdlist32::Command cmd;
    weaponunit32::Weapon weapon;
    Original() {
        Word(unit.Obj()+0x1ac)=Word(target.Obj()+0x1ac)=sim;
        Word(parent+0x2c)=0;
    }
    ~Original() { Call(0x6d8240,{},{parent}); }
    static void Init() {
        cmdbuild32::Register();
        weaponunit32::Register();
        HookJump(0x7df390,reinterpret_cast<void*>(ClearTarget));
        for (U f:{0x106fe10,0x106fe30,0x106fe70,0x106fe90,0x1067bd0,0x1067bf0,
                  0x1071e20,0x1071e40,0x1071e80,0x1071ea0,0x1071ee0,0x1071f00,0xb661b0}) Call(f);
        weaponType=Lookup(0x1545264);
        types[0]=bptest::Describe(0x15483f8,0x5c);
        types[1]=bptest::Describe(0x154841c,0x3c);
        types[2]=bptest::Describe(0x1548444,0x3c);
        unit32::Unit source;
        for (U t:types) {
            U storage[0x5c/4]{},ref[2]{},result=0;
            Call(Word(t+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage) && ref[1]==t && !storage[7] && !storage[10]);
            storage[7]=source.Obj();
            storage[10]=P(&result);
            Call(Word(t+0x5c),{},{P(storage)});
            Call(Word(t+0x50),{},{0});
            bptest::ReleaseType(t);
        }
    }
    static void Finish() {
        for (U f:{0x10a8fc0,0x10a8f60,0x10a8f30,0x10a8ed0,0x10a8ea0,0x10a8e40,
                  0x10a7720,0x10a76c0,0x10a7690,0x10a7680,0x109d110,0x109d100}) Call(f);
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool reading) {
        Bind(a,reading,unit.Obj(),cmdqueue32::unitType);
        Bind(a,reading,target.Obj(),cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,cmd.Addr(),cmdlist32::command);
        Bind(a,reading,weapon.Obj(),weaponType);
        Bind(a,reading,parent,cmdbuild32::built);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
    }
    U New(U type) {
        U ref[2]{};
        Call(Word(type+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        return ref[0];
    }
    void Delete(U type,U p) {
        Call(Word(type+0x50),{},{p});
        Check(!Word(target.Obj()+4) && !Word(target.Entity()+4));
    }
    void Save(FILE* file,U n) {
        U k=Kind(n),type=types[k],p=New(type);
        Word(p+0x1c)=unit.Obj();Word(p+0x20)=sim;Word(p+0x24)=n%5;
        Word(p+0x28)=P(&result);Word(p+0x2c)=n%4;
        if (k) {
            Word(p+0x30)=n&1?cmd.Addr():0;
            if (n&2) {
                Word(p+0x34)=target.Obj()+4;
                Word(target.Obj()+4)=p+0x34;
            }
        } else {
            Word(p+0x30)=n&1?parent:0;
            Word(p+0x34)=n%4;
            if (n&2) Call(0x664000,{p+0x38,target.Entity()});
            Word(p+0x40)=floats::Bits(X(n));Word(p+0x44)=floats::Bits(-1);Word(p+0x48)=floats::Bits(3);
            Word(p+0x4c)=n%8-1;Byte(p+0x50)=bool(n&8);
            Word(p+0x54)=n&4?weapon.Obj():0;Word(p+0x58)=Silo(n);
        }
        bvser32::Writer a(file);
        Roots(a,false);
        if (Mode(n)==0) a.Write(type,reinterpret_cast<void*>(p));
        else if (Mode(n)==1) Call(Word(type+20),{},{P(&a),p,0,0});
        else {
            constexpr U direct[]{0x6d9770,0x6d9920,0x6d9a70};
            Call(direct[k],{P(&a)},{p});
        }
        U owner[2]{},link=n&8?P(&result):0;
        Check(Call(0x68fa70,{P(owner),n&16?weapon.Obj():0},{P(&a)})==P(&a));
        Check(Call(0x6d9be0,{P(&link),P(owner)},{P(&a)})==P(&a));
        Call(0x6d9640,{},{parent,P(&a)});
        Delete(type,p);
    }
    void Load(FILE* file,U n) {
        U k=Kind(n),type=types[k],p=New(type);
        bvser32::Reader a(file);
        Roots(a,true);
        if (Mode(n)==0) a.Read(type,reinterpret_cast<void*>(p));
        else if (Mode(n)==1) Call(Word(type+28),{},{P(&a),p,0,0});
        else {
            constexpr U direct[]{0x6d9690,0x6d9880,0x6d99d0};
            Call(direct[k],{P(&a)},{p});
        }
        Check(Word(p+0x1c)==unit.Obj() && Word(p+0x20)==sim && Word(p+0x24)==n%5);
        Check(Word(p+0x28)==P(&result) && Word(p+0x2c)==n%4);
        if (k) {
            Check(Word(p+0x30)==(n&1?cmd.Addr():0));
            Check(Word(p+0x34)==(n&2?target.Obj()+4:0));
        } else {
            Check(Word(p+0x30)==(n&1?parent:0));
            Check(Word(p+0x34)==n%4 && Word(p+0x38)==(n&2?target.Entity()+4:0));
            Check(Word(p+0x40)==floats::Bits(X(n)) && Word(p+0x44)==floats::Bits(-1) &&
                  Word(p+0x48)==floats::Bits(3));
            Check(Word(p+0x4c)==n%8-1 && Byte(p+0x50)==bool(n&8));
            Check(Word(p+0x54)==(n&4?weapon.Obj():0) && int(Word(p+0x58))==Silo(n));
        }
        U owner[2]{},out=0;
        Check(Call(0x68fa00,{P(owner),0,0,0,P(&a),P(&out)})==P(&a));
        Check(out==(n&16?weapon.Obj():0));
        Check(Call(0x6d9b90,{P(owner),P(&a),0,0,0,P(&out)})==P(&a));
        Check(out==(n&8?P(&result):0));
        Call(n%2?0x6d8990:0x6d8c60,{0,0,0,0,P(&a)},{parent});
        Delete(type,p);
    }
};
} // namespace cmdactionser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdactionser::Cases<cmdactionser::Original>(argc,argv,"cmdactionser32.tmp");
}

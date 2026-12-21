#include "attacker_types.h"
#include "command_build.h"
#include "unit_weapon.h"
#include "../cmdactionser_fixture.h"

namespace attacktaskser {
using namespace cmdactionser;
using bvser32::Word;
using bvser32::Lookup;
using cmdlist32::Bind;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U types[2],weaponType,attackType,commandType;
struct Original {
    unit32::Unit unit,target;
    U raw[0xb70/4]{0x1381b24};
    U sim=P(raw),parent=cmdbuild32::NewChild(),result=0;
    cmdlist32::Command cmd;
    weaponunit32::Weapon weapon;
    cmdqueue32::Ring attack,command;
    Original() {
        Word(unit.Obj()+0x1ac)=Word(target.Obj()+0x1ac)=sim;
        Word(parent+0x2c)=0;
    }
    ~Original() { Call(0x6d8240,{},{parent}); }
    static void Init() {
        cmdbuild32::Register();
        weaponunit32::Register();
        attacker32::RegisterTypes();
        for (U fn:{0x6bc220,0x6bc250,0x6be3d0,0x6bc280,
                  0x6e76c0,0x6e76f0,0x6e9a40,0x6e7720}) Call(fn);
        for (U f:{0x106fe10,0x106fe30,0x106fe70,0x106fe90,0x1067bd0,0x1067bf0,
                  0x1067ed0,0x1067ef0,0x1070990,0x10709b0,0x10730f0,0x1073110,0xb661b0}) Call(f);
        weaponType=Lookup(0x1545264);
        attackType=Lookup(0x1545efc);
        commandType=Lookup(0x15576c8);
        types[0]=bptest::Describe(0x1547430,0x84);
        types[1]=bptest::Describe(0x1548b04,0x84);
        Check(attackType && commandType && weaponType);
        Check(types[0]==Call(0x6be4c0) && types[1]==Call(0x6e9b20));
        Check(Call(0x6be4a0)==Lookup(0x154745c));
        unit32::Unit source;
        for (U k=0;k<2;++k) {
            U t=types[k],bases=Word(t+0x2c);
            Check(Word(bases+8)==0 && Word(bases+28)==0x30 && Word(bases+48)==0x3c);
            U storage[0x84/4]{},ref[2]{};
            Call(Word(t+0x54),{},{P(ref),0});
            Check(!ref[0] && ref[1]==t);
            Call(Word(t+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage) && ref[1]==t && !storage[7] && Byte(P(storage)+0x82));
            storage[7]=source.Obj();
            Call(Word(t+0x5c),{},{P(storage)});
            Call(Word(t+0x50),{},{0});
            U temp[26]{};
            Call(0xb5cb00,{0,P(temp)});
            Call(k?0x6e9a20:0x6be3b0,{P(temp)});
            for (int i:{18,20,21,23}) Check(temp[i]==Word(t+4*i));
            std::memset(temp+18,0,24);
            Call(k?0x6e9af0:0x6be480,{P(temp)});
            Call(k?0x6e9b00:0x6be490,{P(temp)});
            for (int i:{18,20,21,23}) Check(temp[i]==Word(t+4*i));
            Call(k?0x6e7680:0x6bc1e0,{0,0,0,0,P(temp)});
            Check(temp[12]-temp[11]==60);
            Call(k?0x6e7640:0x6bc1a0,{0,0,0,0,P(temp)});
            Check(!temp[11] && temp[0]==0x131f4a4);
            bptest::ReleaseType(t);
        }
    }
    static void Finish() {
        U node[3]{},head[2]{};
        U h=P(head),v=P(node),item=v+4;
        Call(0x6be290,{h});
        Call(0x6be290,{item});
        for (U fn:{0x6be2a0,0x6be460,0x6be370,0x6be390}) {
            if (fn==0x6be2a0) Call(0x6be4e0,{item,h});
            else Call(0x6be430,{v,h});
            Check(head[0]==item && head[1]==item && node[1]==h && node[2]==h);
            Call(fn,{fn==0x6be370 || fn==0x6be390?v:item});
            Check(head[0]==h && head[1]==h && node[1]==item && node[2]==item);
        }
        U tmp[26]{};
        Call(0xb5cb00,{0,P(tmp)});
        Call(0x6be790,{0,0,0,0,P(tmp)});
        Check(tmp[0]==0x131f4a4);
        for (U f:{0x10a9520,0x10a94c0,0x10a82c0,0x10a8260,0x109d400,0x109d3a0,
                  0x10a7720,0x10a76c0,0x10a7690,0x10a7680,0x109d110,0x109d100}) Call(f);
        attacker32::ReleaseTypes();
        cmdbuild32::Finish();
    }
    template<class A> void Roots(A& a,bool reading) {
        Bind(a,reading,unit.Obj(),cmdqueue32::unitType);
        Bind(a,reading,target.Obj(),cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,cmd.Addr(),cmdlist32::command);
        Bind(a,reading,weapon.Obj(),weaponType);
        Bind(a,reading,parent,cmdbuild32::built);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
    }
    U New(U k) {
        U ref[2]{};
        Call(Word(types[k]+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==types[k]);
        return ref[0];
    }
    void Drop(U k,U p) {
        if (k) Byte(p+0x83)=0;
        else Word(p+0x50)=0;
        Call(Word(types[k]+0x50),{},{p});
        Check(attack.next==&attack && command.next==&command && !Word(target.Entity()+4));
    }
    void Save(FILE* file,U i) {
        U k=i%2,n=i*0x9e3779b9u,mode=(i/2)%5,type=types[k],p=New(k);
        U t=p+(k?0x50:0x54),pos=t+0x20;
        Word(p+0x1c)=unit.Obj();Word(p+0x20)=sim;Word(p+0x24)=i%7;
        Word(p+0x28)=P(&result);Word(p+0x2c)=i%4;
        Word(p+0x48)=n&2?parent:0;
        Word(p+0x4c)=n&4?cmd.Addr():0;
        Word(t)=i%3;
        if (n&8) Call(0x664000,{t+4,target.Entity()});
        Word(t+12)=floats::Bits(X(i));Word(t+16)=floats::Bits(-1);Word(t+20)=floats::Bits(3);
        Word(t+24)=i%9-1;Byte(t+28)=bool(n&16);
        Word(pos)=floats::Bits(-X(i));Word(pos+4)=floats::Bits(9);Word(pos+8)=floats::Bits(.5f);
        Byte(p+0x80)=bool(n&32);Byte(p+0x81)=bool(n&64);Byte(p+0x82)=bool(n&128);
        if (k) { Word(p+0x7c)=n;Byte(p+0x83)=bool(n&256); }
        else Word(p+0x50)=n&256?weapon.Obj():0;
        if (n&512) reinterpret_cast<cmdqueue32::Ring*>(p+0x34)->Add(attack);
        if (n&1024) reinterpret_cast<cmdqueue32::Ring*>(p+0x40)->Add(command);
        bvser32::Writer a(file);
        Roots(a,false);
        auto owned=[&] {
            U owner[2]{},ref[2]{};
            Call(k?0x6e9de0:0x6be8d0,{},{P(ref),p});
            Check(ref[0]==p && ref[1]==type);
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
        };
        if (mode<3) {
            Bind(a,false,p,type);
            if (!mode) a.Write(type,reinterpret_cast<void*>(p));
            else if (mode==1) Call(Word(type+20),{},{P(&a),p,0,0});
            else if (i%3==0) Call(k?0x6ea0e0:0x6beba0,{P(&a)},{p});
            else if (i%3==1) Call(k?0x6e9d80:0x6be750,{p},{P(&a)});
            else Call(k?0x6e9dd0:0x6be8c0,{p},{P(&a)});
        } else if (mode==3) owned();
        a.Write(attackType,&attack);
        a.Write(commandType,&command);
        if (mode==4) owned();
        Drop(k,p);
    }
    void Load(FILE* file,U i) {
        U k=i%2,n=i*0x9e3779b9u,mode=(i/2)%5,type=types[k],p=0;
        bvser32::Reader a(file);
        Roots(a,true);
        auto owned=[&] {
            U owner[2]{};
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            Check(Word(info) && Word(info+4)==type);
            Word(info+16)=2;
            p=Word(info);
        };
        if (mode<3) {
            Bind(a,true,p=New(k),type);
            if (!mode) a.Read(type,reinterpret_cast<void*>(p));
            else if (mode==1) Call(Word(type+28),{},{P(&a),p,0,0});
            else if (i%3==0) Call(k?0x6e9f90:0x6bea80,{P(&a)},{p});
            else if (i%3==1) Call(k?0x6e9d70:0x6be740,{p},{P(&a)});
            else Call(k?0x6e9dc0:0x6be8b0,{p},{P(&a)});
        } else if (mode==3) owned();
        a.Read(attackType,&attack);
        a.Read(commandType,&command);
        if (mode==4) owned();
        U t=p+(k?0x50:0x54),pos=t+0x20;
        Check(Word(p+0x1c)==unit.Obj() && Word(p+0x20)==sim && Word(p+0x24)==i%7);
        Check(Word(p+0x28)==P(&result) && Word(p+0x2c)==i%4);
        Check(Word(p+0x48)==(n&2?parent:0) && Word(p+0x4c)==(n&4?cmd.Addr():0));
        Check(Word(t)==i%3 && Word(t+4)==(n&8?target.Entity()+4:0));
        Check(Word(t+12)==floats::Bits(X(i)) && Word(t+16)==floats::Bits(-1) && Word(t+20)==floats::Bits(3));
        Check(Word(t+24)==i%9-1 && Byte(t+28)==bool(n&16));
        Check(Word(pos)==floats::Bits(-X(i)) && Word(pos+4)==floats::Bits(9) && Word(pos+8)==floats::Bits(.5f));
        Check(Byte(p+0x80)==bool(n&32) && Byte(p+0x81)==bool(n&64) && Byte(p+0x82)==bool(n&128));
        if (k) Check(Word(p+0x7c)==n && Byte(p+0x83)==bool(n&256));
        else Check(Word(p+0x50)==(n&256?weapon.Obj():0));
        Check(P(attack.next)==(n&512?p+0x34:P(&attack)));
        Check(P(command.next)==(n&1024?p+0x40:P(&command)));
        Drop(k,p);
    }
};
} // namespace attacktaskser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdactionser::Cases<attacktaskser::Original>(argc,argv,"attacktaskser32.tmp");
}

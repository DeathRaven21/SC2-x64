#include "condition_task_archive.h"
#include "../conditiontask_fixture.h"

namespace conditiontask {
using namespace condition32;
using brain32archive::armyType;
using brain32archive::type;
struct Original {
    Catalog catalog;
    static void Register() {
        RegisterTasks();
        bptest::Describe(0x153fb20,0x58);
        Require(Call(0x630a00)==task && Call(0x927790)==task && Call(0x92ea70)==ints);
        U t[26]{},ref[2]{},storage[22]{};
        Call(0xb5cb00,{0,P(t)});
        t[0]=Word(task);
        for (U f:{0x928230,0x92b680,0x92bcd0,0x92bce0}) Call(f,{P(t)});
        for (U n:{0,2,3,5}) Require(t[18+n]==Word(task+0x48+n*4));
        Call(0x9281f0,{0,0,0,0,P(t)});
        bptest::ReleaseType(task);
        Call(0x92c300,{},{P(ref)});
        CheckType(ref[0]);
        Call(0x92c380,{},{ref[0]});
        Call(0x92c3a0,{},{P(ref),P(storage)});
        Require(ref[0]==P(storage) && ref[1]==task);
        CheckType(ref[0]);
        Call(0x92c400,{},{P(storage)});
    }
    static void Finish() {
        for (U f:{0x409980,0x409ab0,0x632a40}) Require(!Word(Call(f)+0x24));
        FinishTasks();
    }
    U Setup(U army,const Sample& d,bool read) {
        if (read && d.Mode()<2) return 0;
        U brain=Word(army+0x26c)=brain32archive::Create();
        Word(brain+0x34)=army;
        if (read && d.Mode()<4) return brain;
        U p=CreateTask(brain,brain32archive::Stage());
        U thread=Word(p+12);
        Word(thread+20)=d.Delay();
        if (d.Wait()) Call(0x4087f0,{thread});
        if (read) {
            Word(p+0x18)=0;
            if (d.Prefix()) {
                U e=MakeItem();
                catalog.Fill(e,d.Rule(1));
                Append(p,e);
            }
            return brain;
        }
        if (d.Mode()<2) Call(0x630580,{0,0,0,0,brain});
        for (U offset:{0x2c,0x3c}) Call(Slot(intIndex,2),{0,intIndex},{p+offset,d.Count()});
        for (U n=0;n<d.Count();++n) {
            U e=MakeItem();
            catalog.Fill(e,d.Rule(n));
            Append(p,e);
            Word(Word(p+0x30)+n*4)=d.Count()-1-n;
            Word(Word(p+0x40)+n*4)=n;
        }
        if (d.HasNull()) Append(p,0);
        Word(p+0x4c)=d.Period();
        Word(p+0x50)=d.First();
        Word(p+0x54)=d.Query();
        return brain;
    }
    template<class Archive> void Transfer(Archive& a,U army,const Sample& d,bool read) {
        U b=Word(army+0x26c),owner[2]{};
        catalog.Bind(a,read);
        cmdlist32::Bind(a,read,army,armyType);
        if (d.Mode()>=2) cmdlist32::Bind(a,read,b,type);
        auto object=[&](U slot,U t) {
            if (read) {
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                Require(Word(info) && Word(info+4)==t);
                Word(info+16)=2;
                Word(slot)=Word(info);
            } else {
                U r[]{Word(slot),t};
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(r),2,P(owner)});
            }
        };
        if (d.Mode()==0) {
            if (read) Call(0xb66560,{armyType,0,0,0,P(&a)},{army,0});
            else Call(0xb66df0,{P(&a),0,0,0,armyType},{army,0});
        } else if (d.Mode()==1) object(army+0x26c,type);
        else if (d.Mode()<4) {
            if (d.Mode()==3) object(b+0xec,rootplan32::stageType);
            if (read) Call(0x63bbf0,{P(owner),0,0,0,0,P(&a)},{b+0xd0});
            else Call(0x63beb0,{P(owner),Word(b+0xd0)},{P(&a)});
            if (d.Mode()==2) object(b+0xec,rootplan32::stageType);
        } else {
            U p=Word(b+0xd0);
            switch (d.Mode()) {
            case 4: Call(read?0x928260:0x928270,{},{P(&a),p,1,0}); break;
            case 5: Call(read?0x92cda0:0x92cdb0,{read?P(&a):p,p},{P(&a)}); break;
            case 6: Call(read?0x92da80:0x92da90,{read?P(&a):p,p},{P(&a)}); break;
            case 7:
                if (read) Call(0x92e090,{},{p,P(&a)});
                else Call(0x92e270,{P(&a)},{p});
                break;
            }
        }
        U p=Word(Word(army+0x26c)+0xd0);
        if (read) {
            U v[4]{};
            if (d.i&1) Call(0x92e7f0,{P(&a)},{P(v),P(owner)});
            else Call(0x92e9c0,{0,0,0,0,P(&a)},{P(v),P(owner)});
            Require(v[2]-v[1]==d.Count()*4 && !std::memcmp(reinterpret_cast<void*>(v[1]),
                    reinterpret_cast<void*>(Word(p+0x30)),d.Count()*4));
            Call(0xbbc8a0,{},{v[1]});
        } else if (d.i&1) Call(0x92e860,{0,0,0,0,0,P(&a)},{p+0x2c,P(owner)});
        else Call(0x92e9f0,{},{P(&a),p+0x2c,P(owner)});
    }
    void Write(FILE* file,U i) {
        Sample d{i};
        armyserde32::Army army;
        Setup(army.p,d,false);
        Writer a(file);
        Transfer(a,army.p,d,false);
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        armyserde32::Army army;
        Setup(army.p,d,true);
        {
            Reader a(file);
            Transfer(a,army.p,d,true);
        }
        U b=Word(army.p+0x26c),p=Word(b+0xd0),s=Word(b+0xec),thread=Word(p+12);
        Require(p && Word(b+0x34)==army.p && Word(p+0x18)==b && thread && !(Word(p+20)&255));
        Require(Word(thread+12)==s && Word(thread+16)==p && Word(thread+20)==d.Delay());
        Require(bool(Word(thread+24)&255)==d.Wait() && Word(s+(d.Wait()?8:0))==thread);
        if (d.Mode()<2) Require(Word(b+0xd8) && Word(Word(b+0xd8)+0x30)==b);
        CheckType(p);
        Require(Word(p+0x4c)==d.Period() && Word(p+0x50)==d.First() && Word(p+0x54)==d.Query());
        U first=Word(p+0x20);
        Require(Word(p+0x24)-first==4*(d.Count()+d.Prefix()+d.HasNull()));
        if (d.Prefix()) catalog.Check(Word(first),d.Rule(1));
        for (U n=0;n<d.Count();++n) {
            catalog.Check(Word(first+4*(n+d.Prefix())),d.Rule(n));
            Require(Word(Word(p+0x30)+4*n)==d.Count()-1-n && Word(Word(p+0x40)+4*n)==n);
        }
        if (d.HasNull()) Require(!Word(Word(p+0x24)-4));
        U e=Word(army.p+0x274)=Call(0xefe00e,{},{0x84});
        Call(0x8a2f60,{e});
        if (d.Wait()) Call(0x408830,{thread});
        for (U k=0;k<8;++k) {
            *reinterpret_cast<float*>(e+0x38)=d.Energy()+float(k)/8;
            *reinterpret_cast<float*>(e+0x3c)=d.Mass()-float(k)/8;
            Call(0x408ec0,{0,s});
            Call(0x928090,{0,0,0,0,p});
            std::printf(" %u,%u:",Word(p+0x50),Word(p+0x54));
            for (U j=0;j<d.Count();++j) std::printf("%u",Word(Word(first+4*j)+0xec)&255);
        }
    }
};
} // namespace conditiontask
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<conditiontask::Original>(argc>1 ? std::atoi(argv[1]):512,"conditiontask32.tmp");
}

#include "base_archive.h"
#include "../basebrain_fixture.h"

namespace basebrain {
using namespace strategy32;
using brain32archive::armyType;
using brain32archive::type;
using items::Byte;
struct Original {
    U sim[0xb70/4]{0x1381b24};
    unit32::Unit unit;
    static void Register() {
        condition32::RegisterTasks();
        strategy::Register();
        bases::Register();
    }
    static void Finish() {
        for (U f:{0x409980,0x409ab0,0x632a40}) Require(!Word(Call(f)+0x24));
        bases::Finish();
        strategy::Finish();
        condition32::FinishTasks();
    }
    static U& Entry(U m,Case d) {
        stats32::Text key{};
        stats32::Init(key,"");
        squad32::Text(P(&key),d.Name());
        U result=Call(0x972590,{0,P(&key)},{m+0x54});
        stats32::Take(key);
        return Word(result);
    }
    static U& Job(U base,U n) { return Word(base+0x38+4*n); }
    U& UnitBase() { return Word(unit.Obj()+0x880); }
    U& UnitItem() { return Word(unit.Obj()+0x884); }
    void Setup(U army,Case d,bool read) {
        Word(army+8)=d.Index();
        UnitBase()=UnitItem()=0;
        if (read && d.Mode()<2) return;
        U b=Word(army+0x26c)=brain32archive::Create();
        if (read) return;
        Word(b+0x34)=army;
        Word(b+0xcc)=P(sim);
        U stage=Word(b+0xec)=brain32archive::Stage();
        Call(0x630580,{0,0,0,0,b});
        U m=Word(b+0xd4)=strategy::New();
        Word(m+0x4c)=b;
        for (U off:{0xb8,0xd4}) std::memset(reinterpret_cast<void*>(m+off),0,12);
        if (d.StrategyFirst()) Call(0x408e30,{0,0,0,0,m+0x34,stage},{0});
        U p=UnitBase()=Entry(m,d)=bases::New();
        Word(p+0x34)=b;
        Word(p+0x44)=resources::Create();
        Word(Word(p+0x44)+0x20)=P(sim);
        squad32::Text(p+0x4c,d.Name());
        Word(p+0x68)=1;
        Word(p+0x6c)=Word(p+0x70)=0;
        std::memset(reinterpret_cast<void*>(p+0x90),0,0x24);
        bases::Count(p,"alpha")=3;
        static constexpr U create[]{0x94e720,0x94dd20,0x94f490};
        for (U n=0;n<3;++n) {
            U k=d.Kind(n);
            U task=Job(p,n)=Call(0xefe00e,{},{jobs::sizes[k]});
            Require(Call(create[n],{b,0,0,0,task})==task);
            squad32::Text(task+0x38,d.Name());
            if (n<2) {
                Word(Word(task+0x60))=unit.Entity();
                Word(task+0x64)+=4;
            } else std::memset(reinterpret_cast<void*>(task+0x58),0,12);
            for (U j=0;j<3;++j) {
                U item=items::New(items::roles[k-1]);
                Word(item+4)=b;
                Word(item+0x40)=U(d.Priority(j));
                Word(item+0x48)=0;
                Word(item+0x60)=d.i+n;
                squad32::Text(item+0x24,d.Name());
                jobs::Append(task,item);
            }
            if (d.Wait(n)) Call(0x4087f0,{Word(task+12)});
        }
        UnitItem()=jobs::At(Job(p,d.UnitJob()),0);
        if (!d.StrategyFirst()) Call(0x408e30,{0,0,0,0,m+0x34,stage},{0});
        U conditions=condition32::CreateTask(b,stage);
        Word(conditions+0x4c)=12;
        Word(conditions+0x50)=Word(conditions+0x54)=0;
        Word(Word(conditions+12)+20)=d.Delay();
    }
    template<class A> void Transfer(A& a,U army,Case d,bool read) {
        cmdlist32::Bind(a,read,P(sim),Lookup(0x153feb4));
        cmdlist32::Bind(a,read,army,armyType);
        cmdlist32::Bind(a,read,unit.Obj(),Lookup(0x1541984));
        U b=Word(army+0x26c),owner[2]{};
        if (d.Mode()>=2) cmdlist32::Bind(a,read,b,type);
        auto links=[&] {
            constexpr U load[]{0x7ad4f0,0x7ad580,0x7ad610},save[]{0x7ad550,0x7ad5e0,0x7ad680};
            for (U j=0;j<3;++j) {
                U slot=unit.Obj()+0x880+4*j;
                if (read) Call(load[j],{P(owner),0,0,0,P(&a),slot});
                else Call(save[j],{P(owner),Word(slot)},{P(&a)});
            }
        };
        if (d.BaseFirst()) links();
        if (d.Mode()==1) {
            if (read) {
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                Require(Word(info) && Word(info+4)==type);
                Word(info+16)=2;
                Word(army+0x26c)=Word(info);
            } else {
                U r[]{b,type};
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(r),2,P(owner)});
            }
        } else {
            U obj=d.Mode()?b:army,t=d.Mode()?type:armyType;
            if (read) Call(0xb66560,{t,0,0,0,P(&a)},{obj,0});
            else Call(0xb66df0,{P(&a),0,0,0,t},{obj,0});
        }
        if (!d.BaseFirst()) links();
    }
    void Dispose(U m,Case d) {
        U& base=Entry(m,d);
        UnitBase()=UnitItem()=0;
        bases::Destroy(base);
        base=0;
    }
    void Write(FILE* f,U i) {
        armyserde32::Army army;
        Setup(army.p,{i},false);
        {
            Writer a(f);
            Transfer(a,army.p,{i},false);
        }
        Dispose(Word(Word(army.p+0x26c)+0xd4),{i});
    }
    void Read(FILE* f,U i) {
        Case d{i};
        armyserde32::Army army;
        Setup(army.p,d,true);
        U existing=Word(army.p+0x26c);
        {
            Reader a(f);
            Transfer(a,army.p,d,true);
        }
        U b=Word(army.p+0x26c),stage=Word(b+0xec),m=Word(b+0xd4),p=Entry(m,d);
        Require(!existing || existing==b);
        Require(Word(b+0x34)==army.p && Word(b+0xcc)==P(sim) && stage && p && p==UnitBase());
        Require(Word(p+0x34)==b && Word(Word(p+0x44)+0x20)==P(sim));
        Require(bases::Count(p,"alpha")==3 && UnitItem()==jobs::At(Job(p,d.UnitJob()),0));
        U threads[3]{};
        for (U n=0;n<3;++n) {
            U task=Job(p,n),thread=threads[n]=Word(task+12);
            Require(thread && Word(thread+12)==stage && Word(thread+16)==task && !Byte(task+20));
            Require(Word(task+0x18)==b && items::Text(task+0x38)==d.Name() && Byte(thread+24)==d.Wait(n));
            if (n<2) Require(Word(Word(task+0x60))==unit.Entity());
            for (U j=0;j<3;++j) {
                U item=jobs::At(task,j);
                items::CheckRole(item,d.Kind(n)-1);
                Require(Word(item+4)==b && Word(item+0x40)==U(d.Priority(j)) && Word(item+0x60)==d.i+n);
            }
        }
        sim[0x920/4]=d.Index()+1;
        Call(0x408ec0,{0,stage});
        for (U n=0;n<3;++n) if (d.Wait(n)) Call(0x408250,{Job(p,n),0},{0});
        ++sim[0x920/4];
        Call(0x408ec0,{0,stage});
        for (U n=0;n<3;++n) {
            U task=Job(p,n);
            d.Show(n,Word(task+0x34),Word(jobs::At(task,0)+0x40),Word(threads[n]+20));
        }
        Require(UnitItem()==jobs::At(Job(p,d.UnitJob()),2));
        Dispose(m,d);
        for (U thread:threads) Require(!Word(thread+16));
    }
};
} // namespace basebrain

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<basebrain::Original>(argc>1?std::atoi(argv[1]):512,"basebrain32.tmp");
}
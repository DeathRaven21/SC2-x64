#include "strategy_manager.h"
#include "../strategybrain_fixture.h"

namespace strategybrain {
using namespace strategy32;
using brain32archive::armyType;
using brain32archive::type;
using triggers::Byte;
struct Original {
    U sim[0xb70/4]{0x1381b24};
    static void Register() {
        condition32::RegisterTasks();
        strategy::Register();
    }
    static void Finish() {
        for (U f:{0x409980,0x409ab0,0x632a40}) Require(!Word(Call(f)+0x24));
        strategy::Finish();
        condition32::FinishTasks();
    }
    void Setup(U army,Case d,bool read) {
        Word(army+8)=d.Index();
        if (read && d.Mode()<2) return;
        U b=Word(army+0x26c)=brain32archive::Create();
        if (read) return;
        Word(b+0x34)=army;
        Word(b+0xcc)=P(sim);
        U stage=Word(b+0xec)=brain32archive::Stage();
        Call(0x630580,{0,0,0,0,b});
        auto conditions=[&] {
            U t=condition32::CreateTask(b,stage);
            Word(t+0x4c)=d.Period();
            Word(t+0x50)=Word(t+0x54)=0;
            Word(Word(t+12)+20)=d.Delay();
        };
        if (d.ConditionsFirst()) conditions();
        if (d.Present()) {
            U m=Word(b+0xd4)=strategy::New();
            Word(m+0x4c)=b;
            Call(0x408e30,{0,0,0,0,m+0x34,stage},{0});
            U budget=Word(m+0x7c)=resources::Create();
            Word(budget+0x20)=P(sim);
            auto* team=teams::Create();
            Word(m+0x74)=P(team);
            team->leader=d.Index()+!d.Leader();
            team->target=d.i;
            Word(m+0xa0)=d.Targets();
            Word(m+0xa4)=d.Leaders();
            Word(m+0xa8)=d.Threat();
            for (U offset:{0xb8,0xd4}) std::memset(reinterpret_cast<void*>(m+offset),0,12);
            if (d.Events()) {
                U e=Word(m+0x60)=triggers::Create(0x936600,triggers::manager);
                Word(e+0x18)=b;
                Word(e+0x54)=d.Period()+2;
                for (U n:{0x1c,0x20,0x50,0x58}) Word(e+n)=0;
                U thread=Call(0x408e30,{0,0,0,0,e,stage},{0});
                Word(thread+20)=d.Delay();
                if (d.Wait()) Call(0x4087f0,{thread});
            }
        }
        if (!d.ConditionsFirst()) conditions();
    }
    template<class A> void Transfer(A& a,U army,Case d,bool read) {
        cmdlist32::Bind(a,read,P(sim),Lookup(0x153feb4));
        cmdlist32::Bind(a,read,army,armyType);
        U b=Word(army+0x26c),owner[2]{};
        if (d.Mode()>=2) cmdlist32::Bind(a,read,b,type);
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
    }
    void Write(FILE* f,U i) {
        armyserde32::Army army;
        Setup(army.p,{i},false);
        {
            Writer a(f);
            Transfer(a,army.p,{i},false);
        }
        if (U m=Word(Word(army.p+0x26c)+0xd4)) {
            resources::Destroy(Word(m+0x7c));
            teams::Delete(reinterpret_cast<teams::Team*>(Word(m+0x74)));
            Word(m+0x7c)=Word(m+0x74)=0;
        }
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
        U b=Word(army.p+0x26c),stage=Word(b+0xec),t=Word(b+0xd0),m=Word(b+0xd4);
        Require(!existing || existing==b);
        Require(Word(b+0x34)==army.p && Word(b+0xcc)==P(sim) && stage);
        Require(Word(b+0xd8) && Word(Word(b+0xd8)+0x30)==b);
        auto check=[&](U task,U delay,bool waiting) {
            U thread=Word(task+12);
            Require(thread && Word(thread+12)==stage && Word(thread+16)==task && !Byte(task+20));
            Require(Word(thread+20)==delay && Byte(thread+24)==waiting);
        };
        check(t,d.Delay(),false);
        Require(Word(t+0x18)==b && Word(t+0x4c)==d.Period());
        Require(bool(m)==d.Present());
        if (!m) return;
        check(m+0x34,0,false);
        Require(Word(m+0x4c)==b && Word(m+0x7c) && Word(Word(m+0x7c)+0x20)==P(sim));
        Require(Word(m+0x74) && Word(m+0x78) && Word(Word(m+0x74)+20)==i);
        U e=Word(m+0x60);
        Require(bool(e)==d.Events());
        if (e) {
            check(e,d.Delay(),d.Wait());
            Require(Word(e+0x18)==b && Word(e+0x54)==d.Period()+2);
        }
        sim[0x920/4]=d.Tick()+1;
        Call(0x408ec0,{0,stage});
        Require(Word(m+0xa8)==d.Threat());
        sim[0x920/4]=d.Tick();
        Call(0x408ec0,{0,stage});
        d.Check(Word(m+0xa0),Word(m+0xa4),Word(m+0xa8),Word(Word(t+12)+20),
                e?Word(Word(e+12)+20):0);
        resources::Destroy(Word(m+0x7c));
        Word(m+0x7c)=0;
    }
};
} // namespace strategybrain
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<strategybrain::Original>(argc>1?std::atoi(argv[1]):512,"strategybrain32.tmp");
}

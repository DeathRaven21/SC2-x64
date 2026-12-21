#include "strategy_resources.h"
#include "command_list.h"
#include "economy.h"
#include "taskcounts.h"
#include "../strategyres_fixture.h"

namespace strategyres {
using namespace strategy32;
using namespace strategy32::resources;
using budgets::Tree;
using budgets::Budget;
struct Original {
    U sim[0xb70/4]{0x1381b24};
    unit32::Unit actors[4];
    static void Register() {
        Redirect();
        taskcounts32::Prepare();
        HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
        unit32::RegisterUnits();
        entityset32::Register();
        econ32::Register();
        for (U f:{0xb5d550,0xb5dff0,0x1084240,0x1084260,0x107fdd0}) Call(f);
        budgets::Register();
        resources::Register();
        bptest::Describe(0x15642f0,0x78);
        bptest::ReleaseType(manager);
        U temp[26]{};
        Call(0x956a20,{P(temp)});
        Require(temp[3]==1);
        Call(0x9569e0,{0,0,0,0,P(temp)});
        Require(temp[0]==0x131f4a4);
        for (U f:{0x956b80,0x956b90,0x95b8d0}) {
            U arg=0;
            Call(f,{P(&arg)});
            Require(arg==1);
        }
    }
    static void Finish() {
        resources::Finish();
        budgets::Finish();
        entityset32::Release();
    }
    static Tree& Budgets(U p) { return *reinterpret_cast<Tree*>(p+8); }
    static U* Entry(U p,U k) { return reinterpret_cast<U*>(Call(0x957010,{p+0x14,P(&k)})); }
    static entityset32::Set& Set(U p,U k) { return *reinterpret_cast<entityset32::Set*>(p+0x28+k*40); }
    void Fill(U p,Plan d) {
        Word(p+0x20)=d.HasSim()?P(sim):0;
        for (U k=0;k<d.Count();++k) {
            auto s=d.Budget(k);
            auto* b=budgets::Create();
            Budgets(p).Budget(k)=P(b);
            b->type=s.Resource();
            b->demand=Bits(s.Value(40));
            b->production=Bits(s.Value(41));
            b->lists[0].Insert(8,Bits(s.Value(42)));
        }
        for (U j=0;j<d.Reservations();++j) {
            auto s=d.Entry(j);
            auto* r=Entry(p,d.Id(j));
            r[0]=s.Reservation();
            for (U index=0;index<4;++index) r[index+1]=Bits(s.Value(index));
        }
        for (U k=0;k<2;++k) {
            auto& set=Set(p,k);
            U count=k?d.Producers():d.Factories();
            set.end=set.start+4*count;
            for (U j=0;j<count;++j) set.values[j]=actors[d.Actor(k,j)].Entity();
        }
    }
    void Check(U p,Plan d,bool existing) {
        bptest::CheckObject(p,manager);
        Require(Word(p+0x20)==(d.HasSim()?P(sim):0) && Budgets(p).count==d.Count()+U(existing));
        for (U k=0;k<d.Count();++k) {
            auto s=d.Budget(k);
            auto* b=reinterpret_cast<Budget*>(Budgets(p).Budget(k));
            Require(b && b->type==s.Resource() && b->demand==Bits(s.Value(40)) &&
                    b->production==Bits(s.Value(41)) && b->lists[0].count==1 &&
                    Word(Word(b->lists[0].head)+16)==Bits(s.Value(42)));
        }
        if (existing) Require(reinterpret_cast<Budget*>(Budgets(p).Budget(7))->demand==Bits(9.f));
        Require(Word(p+0x1c)==d.Reservations()+U(existing));
        for (U j=0;j<d.Reservations();++j) {
            auto s=d.Entry(j);
            auto* r=Entry(p,d.Id(j));
            Require(r[0]==s.Reservation());
            for (U index=0;index<4;++index) Require(r[index+1]==Bits(s.Value(index)));
        }
        if (existing) Require(Entry(p,5)[2]==Bits(123.f));
        for (U k=0;k<2;++k) {
            auto& set=Set(p,k);
            U count=k?d.Producers():d.Factories();
            Require(set.end-set.start==4*count);
            for (U j=0;j<count;++j) Require(Word(set.start+4*j)==actors[d.Actor(k,j)].Entity());
        }
    }
    template<class A> void Bind(A& a,bool read) {
        cmdlist32::Bind(a,read,P(sim),Lookup(0x153feb4));
        for (auto& u:actors) cmdlist32::Bind(a,read,u.Obj(),Lookup(0x1541984));
    }
    void Write(FILE* f,U i) {
        U first=Create(),second=Create();
        Fill(first,{i});
        Fill(second,{i+7});
        U owner[2]{},ref[2]{};
        Call(0x95b900,{first,0,0,0,P(ref)});
        Require(ref[0]==first && ref[1]==manager && Call(0x926de0,{},{P(ref)})==first);
        {
            Writer a(f);
            Bind(a,false);
            U alias=Budgets(second).count?Budgets(second).Budget(0):0;
            Call(0x95c860,{P(owner),alias},{P(&a)});
            if (i%3==0) a.Write(manager,reinterpret_cast<void*>(first));
            else if (i%3==1) Call(0x95b8c0,{P(&a),first});
            else Call(0x95d420,{},{first,P(&a)});
            Call(0x926a10,{P(owner),second},{P(&a)});
            U set[]{second+0x50,Lookup(0x154e418)};
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(set),1,P(owner)});
        }
        Destroy(second);
        Destroy(first);
    }
    void Read(FILE* f,U i) {
        U first=Create(),second=0,alias=0,owner[2]{};
        auto* old=budgets::Create();
        old->demand=Bits(9.f);
        Budgets(first).Budget(7)=P(old);
        Entry(first,5)[2]=Bits(123.f);
        if (Plan{i}.Reservations()) Entry(first,0)[2]=Bits(-123.f);
        {
            Reader a(f);
            Bind(a,true);
            Call(0x95c800,{P(owner),0,0,0,P(&a),P(&alias)});
            if (i%3==0) a.Read(manager,reinterpret_cast<void*>(first));
            else if (i%3==1) Call(0x95b8b0,{P(&a),first});
            else Call(0x95d110,{},{first,P(&a)});
            Call(0x926880,{P(owner),0,0,0,0,P(&a)},{P(&second)});
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            Require(second && Word(info)==second+0x50 && Word(info+4)==Lookup(0x154e418));
        }
        Require(alias==(Budgets(second).count?Budgets(second).Budget(0):0));
        Check(first,{i},true);
        Check(second,{i+7},false);
        Destroy(second);
        Destroy(first);
    }
};
} // namespace strategyres
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simarmy::Cases<strategyres::Original>(argc>1 ? std::atoi(argv[1]):512,"strategyres32.tmp");
}

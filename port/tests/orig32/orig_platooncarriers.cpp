#include "platoon.h"
#include "ai_occupancy.h"
#include "../platoon_carriers_fixture.h"

namespace pcarr {
using namespace platoon32;
struct Original {
    using Category=category32::Category;
    static inline Original* current=nullptr;
    Case test;
    World world;
    Category exp{},empty{};
    unit32::Unit units[actors];
    buildcheck::Blueprint types[actors];
    U carriers[actors][14]{};
    Platoon team,pool;
    static U __thiscall Lookup(void*,const char* name) {
        return P(!std::strcmp(name,"EXPERIMENTAL")?&current->exp:&current->empty);
    }
    static U __thiscall Parse(void*,Category* out,const char* name) {
        bool heavy=!std::strcmp(name,"TRANSPORTATION EXPERIMENTAL");
        Check(heavy || !std::strcmp(name,"TRANSPORTATION -EXPERIMENTAL"));
        auto q=current->test;
        out->Init();
        for (int i=0;i<q.Count();++i)
            if (q.Available(i) && q.Heavy(i)==heavy) out->Add(i+40);
        return P(out);
    }
    explicit Original(Case q) : test(q) {
        current=this;
        auto sim=P(&world.sim);
        world.sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        world.sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        exp.Init();empty.Init();
        team.Init(world,"p","ai","pattern");
        pool.Init(world,q.HasPool()?"ArmyPool":"Other","ai","pattern");
        for (int i=0;i<actors;++i) {
            auto u=units[i].Obj();
            auto p=q.Position(i);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&p,12);
            if (i>=q.Count()) continue;
            U bp=types[i].Obj();
            Word(bp)=0x135aef0;Word(bp+0x5c)=i+40;Word(bp+0x7f8)=q.Required(i);
            if (q.Heavy(i)) exp.Add(i+40);
            Word(u+0x198)=1+i;Word(u+0x19c)=bp;Word(u+0x1ac)=sim;Word(u+0x1b0)=P(world.army);
            Word(u+0x18c)=q.Dead(i)?256:0;Word(u+0x35c)=q.Move(i);
            if (q.Carrier(i)) {
                carriers[i][0]=0x1368974;carriers[i][13]=q.Slots(i);
                Word(u+0x864)=P(carriers[i]);
            }
            bool reserve=i<q.Pool();
            Call(0x8421d0,{0,0,0,0,0,reserve?0u:4u},{reserve?pool.Obj():team.Obj(),u});
        }
    }
    ~Original() { exp.Reset();empty.Reset();current=nullptr; }
    void Sorted() {
        auto goal=test.Goal();
        Point p{};
        Call(0x907560,{P(&p),P(&goal)});
        U order[actors]{};
        int n=test.SortCount();
        for (int i=0;i<n;++i) order[i]=units[i].Obj();
        Value(Call(0x907580,{0,order[0],0,0,P(&p),order[n-1]}));
        U sample[actors]{};
        std::memcpy(sample,order,n*4);
        U x=porder::Bits(p.x),y=porder::Bits(p.y),z=porder::Bits(p.z);
        auto report=[&](int count) {
            for (int i=0;i<count;++i) Value((sample[i]-units[0].Obj())/sizeof(*units));
        };
        Call(0x908a90,{P(sample),0,P(sample+n)},{x,y,z});
        report(n);
        switch (test.t%3) {
        case 0: Call(0x9091b0,{P(sample+n),P(sample)},{x,y,z});break;
        case 1: Call(0x9092e0,{P(sample+n),P(sample)},{x,y,z});break;
        default: Call(0x909330,{P(sample+n-1),0,P(sample+n-1)},{P(sample),sample[n-1],x,y,z});
        }
        report(n);
        Call(0x908ad0,{0,P(sample+n-1)},{P(sample),x,y,z});
        report(n);
        int small=n<32?n:32;
        std::memcpy(sample,order,small*4);
        Call(0x908b10,{0,P(sample)},{P(sample+small),x,y,z});
        report(small);
        Call(0x908320,{},{P(order),P(order+n),U(test.Budget()),porder::Bits(p.x),porder::Bits(p.y),porder::Bits(p.z)});
        for (int i=0;i<n;++i) Value((order[i]-units[0].Obj())/sizeof(*units));
    }
    void Report(const UnitSet& list) {
        Value((list.end-list.start)/4);
        for (U i=list.start;i<list.end;i+=4) Value(Word(Word(i)+0x190)-1);
    }
    void Select(int slots,int count) {
        UnitSet list;
        auto p=test.Goal();
        Value(Call(0x906e10,{0,P(world.army)},{P(&list),U(slots),U(count),P(&p)})&255);
        Report(list);
    }
    void Team() {
        UnitSet list;
        Value(Call(0x907c70,{0,team.Obj()})&255);Value(Call(0x907c70,{0,pool.Obj()})&255);
        Value(Call(0x907610,{},{P(&list),P(world.army),team.Obj()})&255);
        Report(list);
        Call(0x842170,{team.Obj(),0,0,0,0,5},{P(&list)});
        Value(Call(0x907c70,{0,team.Obj()})&255);
    }
};
} // namespace pcarr
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();platoon32::Register();
    int result=pcarr::Run<pcarr::Original>(argc>1?std::atoi(argv[1]):512);
    Call(0x10b1060);Call(0x10b0fa0);
    return result;
}

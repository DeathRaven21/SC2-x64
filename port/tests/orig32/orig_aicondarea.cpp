#include "ai_brain_lua.h"
#include "skirmish_types.h"
#include "statvalues.h"
#include "catalog_tree.h"
#include "spatial_entities.h"
#include "unit_runtime.h"
#include "../aicondarea_fixture.h"

namespace aicondarea {
using namespace aibrain32;
struct Original {
    Sim sim;
    Brain brain;
    Army army{brain,sim};
    U enemy[0x200/4]{0x137c9bc},enemyMask=2;
    U strategy[0xfc/4]{},base[0xb8/4]{};
    U pool[0x134/4]{},squad[0x60/4]{},squads[1]{P(squad)},members[N]{};
    U reconVT[32]{},recon=P(reconVT);
    rulecatalog::Tree bases;
    spatial32::Space space{64,64};
    unit32::Unit units[N];
    U bp[N][0x530/4]{};
    alignas(8) U status[0x118/4]{};
    Trial t{};
    static inline Original* current;
    skirmish32::Condition& Spec() { return *reinterpret_cast<skirmish32::Condition*>(status+2); }
    U plan[0xcc/4]{},replyPlan=0;
    static U __thiscall Lookup(void*,const stats32::Text* id) {
        std::printf("[%s]",id->c_str());
        return current->replyPlan;
    }
    static U __thiscall Parse(void* rules,category32::Category* cat,const char* name) {
        Check(!std::strcmp(name,"STRUCTURE"));
        cat->Init();cat->helper=P(rules);
        for (U i=0;i<N;i+=2) cat->Add(i+32);
        return P(cat);
    }
    static U __thiscall Pool(void*,const char* name) {
        Check(!std::strcmp(name,"ArmyPool"));
        return P(current->pool);
    }
    static U __thiscall Recon(void*) { return P(&current->recon); }
    static U __thiscall Blip(void*,U unit) {
        U i=(unit-P(current->units))/sizeof(unit32::Unit);
        Check(i<N);
        return current->t.Visible(i) ? P(&current->recon):0;
    }
    Original() {
        current=this;
        sim.data[0x928/4]=P(&space);
        sim.rules.vt[0x98/4]=P(reinterpret_cast<void*>(Lookup));
        sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        brain.At(0xd4)=P(strategy);
        strategy[0x4c/4]=P(&brain);
        bases.Add("main",base);
        bases.Finish(P(strategy)+0x54);
        army.methods[0x64/4]=P(reinterpret_cast<void*>(Pool));
        army.methods[0x20/4]=P(reinterpret_cast<void*>(Recon));
        reconVT[0x4c/4]=P(reinterpret_cast<void*>(Blip));
        enemy[2]=1;
        army.data[(0xe0+2*32+8)/4]=P(&enemyMask);
        army.data[(0xe0+2*32+12)/4]=P(&enemyMask)+4;
        pool[0x38/4]=P(squads);pool[0x3c/4]=P(squads+1);
        squad[2]=P(members);squad[3]=P(members+N);
        Call(0x928380,{0,0,0,0,P(status)});
        stats32::Init(*reinterpret_cast<stats32::Text*>(status+0xf0/4),"main");
        auto& rule=Spec();
        rule.set1.helper=rule.set2.helper=P(&sim.rules);
        for (U i=0;i<N;++i) {
            auto& u=units[i];
            members[i]=u.Entity();
            Word(u.Obj()+0x198)=t.Id(i);
            Word(u.Obj()+0x19c)=P(bp[i]);
            Word(u.Obj()+0x1b0)=t.Enemy(i) ? P(enemy):P(&army);
            bp[i][0x5c/4]=32+i;bp[i][0x524/4]=floats::Bits(t.Mass(i));
            space.Add(u.Entity(),0x100);
            if (i%3!=1) rule.set1.Add(32+i);
            if (i%2) rule.set2.Add(32+i);
        }
    }
    ~Original() {
        for (auto& u:units) space.Remove(u.Entity());
        Call(0x927b40,{P(status)});
        brain.At(0xd4)=0;
        current=nullptr;
    }
    void Select(const char* name,bool found) {
        replyPlan=found ? P(plan):0;
        stats32::Text text{};
        stats32::Init(text,name);
        U a[7];
        std::memcpy(a,&text,sizeof(a));
        // The original entry consumes the by-value string.
        Call(0x9635e0,{0,0,0,0,P(strategy)},{a[0],a[1],a[2],a[3],a[4],a[5],a[6]});
        Check(strategy[0x50/4]==replyPlan);
    }
    U Structures(Trial t,U index) {
        auto center=t.Center();
        return CallSSE(0x965840,{0,P(strategy)},{P(&center),floats::Bits(t.Radius()),index});
    }
    void Prepare(Trial trial) {
        t=trial;
        auto& rule=Spec();
        rule.i=t.First();rule.j=t.Second();rule.flag=t.Complete();rule.number=t.Threshold();
        stats32::Init(rule.category1,t.n%13 ? "one":"");
        stats32::Init(rule.category2,t.n%9 ? "two":"");
        auto p=t.Center();
        std::memcpy(base+0xa0/4,&p,12);
        base[0xac/4]=floats::Bits(t.Radius());
        squad[0x28/4]=t.n%17==0;
        for (U i=0;i<N;++i) {
            auto u=units[i].Obj();
            Word(u+0x18c)=t.Building(i)+256*t.Dead(i);
            Word(u+0x1a8)=256*t.Destroyed(i);
            Word(u+0xdc)=floats::Bits(t.Building(i) ? .75f:1.f);
            Word(u+0x31c)=U(t.Excluded(i))<<22;
            auto pos=t.Position(i);auto box=Bounds(pos);
            space.Update(units[i].Entity(),&pos,&box);
        }
    }
    bool Evaluate(int k,Trial trial) {
        status[0xe8/4]=Spec().kind=k;
        U u=trial.n%7 ? units[0].Obj():0;
        return Call(0x928c50,{},{P(status),P(&brain),u})&255;
    }
};
} // namespace aicondarea
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    aibrain32::Setup();
    spatial32::Prepare();
    return aicondarea::Cases<aicondarea::Original>(argc,argv);
}

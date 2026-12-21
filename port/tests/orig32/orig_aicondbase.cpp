#include "ai_brain_lua.h"
#include "skirm_resource.h"
#include "skirmish_types.h"
#include "catalog_tree.h"
#include "statvalues.h"
#include "unit_runtime.h"
#include "../aicondbase_fixture.h"

namespace aicondbase {
using namespace aibrain32;
struct Original {
    Trial t;
    script32::State vm;
    Sim sim;
    Brain brain;
    skirmres::Original budgets[2];
    rulecatalog::Tree baseTree,counts;
    U strategy[0xfc/4]{},base[0xb8/4]{},factory[0x80/4]{},item[0x70/4]{};
    U bp[5][0x60/4]{},target[0x530/4]{},members[5]{},points[30]{};
    unit32::Unit units[5];
    alignas(8) U status[0x118/4]{};
    skirmish32::Condition& Spec() { return *reinterpret_cast<skirmish32::Condition*>(status+2); }

    explicit Original(Trial trial) : t(trial) {
        sim.data[0x8dc/4]=P(vm.wrapper);
        brain.At(0xcc)=P(&sim);
        brain.At(0xd4)=P(strategy);
        strategy[0x4c/4]=P(&brain);
        strategy[0x7c/4]=budgets[0].m;
        base[0x44/4]=budgets[1].m;
        baseTree.Add("initial",base);
        baseTree.Finish(P(strategy)+0x54);
        counts.Add("a",reinterpret_cast<void*>(3));
        counts.Add("b",reinterpret_cast<void*>(2));
        counts.Add("alpha",reinterpret_cast<void*>(1));
        counts.Add("extraLongUnitIdentifier",reinterpret_cast<void*>(5));
        counts.Finish(P(base)+0x74);
        base[0x38/4]=P(factory);
        base[0x84/4]=P(points);
        base[0x88/4]=P(points+t.Points()*5);
        base[0x90/4]=t.Built();base[0x94/4]=t.Allied();
        base[0x98/4]=t.Engineers();base[0x9c/4]=t.Limit();
        item[0x68/4]=t.Bit(4) ? 0:8;
        sim.rules.reply=t.n%9 ? P(target):0;
        target[0x520/4]=skirmres::Bits(4.f);target[0x524/4]=skirmres::Bits(5.f);
        for (U j=0;j<2;++j) for (U r=0;r<2;++r) {
            auto& b=budgets[j];
            b.Add(0,r,0,-1);
            b.Add(1,r,0,-1);
            for (U key:{0,1,8}) b.Credit(t.Stored(j,r,key),key,r);
            Word(b.Budget(r)+0x2c)=skirmres::Bits(t.Demand(r));
            Word(b.Budget(r)+0x30)=skirmres::Bits(t.Production(r));
        }
        Call(0x928380,{0,0,0,0,P(status)});
        status[0x10c/4]=P(item);
        auto& rule=Spec();
        rule.i=t.Integer();rule.flag=t.Bit(0);rule.number=t.Threshold();
        stats32::Init(rule.category1,t.n%11 ? "factory":"");
        stats32::Init(rule.category2,t.n%13 ? "factory2":"");
        rule.set1.helper=rule.set2.helper=P(&sim.rules);
        for (U i=0;i<5;++i) {
            auto& u=units[i];
            bp[i][0x5c/4]=30+i;
            Word(u.Obj()+0x19c)=P(bp[i]);
            Word(u.Obj()+0x714)=skirmres::Bits(.5f);
            Word(u.Obj()+0x718)=skirmres::Bits(1.5f);
            *reinterpret_cast<bool*>(u.Obj()+0x18d)=t.Dead(i);
            members[i]=u.Entity();
            if (t.Includes(0,i)) rule.set1.Add(30+i);
            if (t.Includes(1,i)) rule.set2.Add(30+i);
        }
        factory[0x60/4]=P(members);factory[0x64/4]=P(members+t.Factories());
    }
    ~Original() {
        Call(0x927b40,{P(status)});
        brain.At(0xd4)=0;
    }
    bool CheckRule(int k) {
        Spec().kind=status[0xe8/4]=k;
        auto& baseName=*reinterpret_cast<stats32::Text*>(status+0xf0/4);
        stats32::Init(baseName,t.Base(k));
        stats32::Init(Spec().one,t.Name(k));
        U u=t.Bit(1) ? units[0].Obj():0;
        auto result=Call(0x928c50,{},{P(status),P(&brain),u})&255;
        Check(!vm.Top());
        stats32::Take(baseName);stats32::Take(Spec().one);
        return result;
    }
};
} // namespace aicondbase
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    aibrain32::Setup();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    for (std::uint32_t fn:{0x1084240,0x1084260,0xb661b0}) Call(fn);
    return aicondbase::Cases<aicondbase::Original>(argc,argv);
}

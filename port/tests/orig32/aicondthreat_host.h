#pragma once
#include "ai_brain_lua.h"
#include "influence_map.h"
#include "skirmish_types.h"
#include "statvalues.h"
#include "catalog_tree.h"
#include "../aicondthreat_fixture.h"

namespace aicondthreat {
struct Original : influence32::Map {
    script32::State vm;
    aibrain32::Brain brain;
    U heights[3]{0,129,129},terrain[6]{P(heights),0,0,0,128,128};
    U sim[0xb70/4]{},army[0x320/4]{0x137c9bc},armies[4]{},target[3]{};
    U strategy[0xfc/4]{},base[0xb8/4]{};
    rulecatalog::Tree bases;
    alignas(8) U status[0x118/4]{};
    skirmish32::Condition& Spec() { return *reinterpret_cast<skirmish32::Condition*>(status+2); }
    Original() {
        army[0x268/4]=P(sim);
        sim[0x8d0/4]=P(terrain);
        sim[0x8dc/4]=P(vm.wrapper);
        sim[0x938/4]=P(armies);
        sim[0x93c/4]=sim[0x940/4]=P(armies+4);
        Call(0xb7f3f0,{P(sim)+0x58});
        for (U offset:{0x100,0x120}) Call(0x402ec0,{0,P(army)+offset});
        for (U i=1;i<=3;++i) {
            U result[3]{};
            Call(0x404650,{0,0,0,0,i,P(result)},{P(army)+(i==1 ? 0x100u:0x120u)});
        }
        Init(P(sim),P(army));
        brain.At(0x34)=P(army);brain.At(0xcc)=P(sim);brain.At(0xd4)=P(strategy);
        bases.Add("home",base);
        bases.Finish(P(strategy)+0x54);
        Call(0x928380,{0,0,0,0,P(status)});
        stats32::Init(*reinterpret_cast<stats32::Text*>(status+0xf0/4),"home");
    }
    ~Original() {
        Call(0x927b40,{P(status)});
        brain.At(0xd4)=0;
        Reset();
        for (U offset:{0x100,0x120}) Call(0x402df0,{0,P(army)+offset});
    }
    bool Evaluate(Trial t,Point center,int kind) {
        target[2]=t.Target();
        brain.At(0x38)=t.Target()<0 ? 0:P(target);
        std::memcpy(base+0xa0/4,&center,12);
        auto& rule=Spec();
        status[0xe8/4]=rule.kind=kind;
        rule.i=kind<41 ? t.Ring():t.Value();
        rule.j=t.Value();
        stats32::Init(rule.one,t.Type());
        stats32::Init(rule.two,t.Second(kind));
        auto result=Call(0x928c50,{},{P(status),P(&brain),0})&255;
        Require(!vm.Top());
        stats32::Take(rule.one);stats32::Take(rule.two);
        return result;
    }
};
} // namespace aicondthreat

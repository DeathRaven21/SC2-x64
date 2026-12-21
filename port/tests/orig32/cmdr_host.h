#pragma once
#include "platoon_order_host.h"
#include "skirm_resource.h"
#include "catalog_tree.h"
#include "statvalues.h"
#include "../cmdr_fixture.h"

namespace cmdr {
using namespace platoon32;

struct Original : porder::Original {
    Scenario q;
    U actor=units[0].Obj();
    U rng[627]{},manager[0x84/4]{},base[0xc4/4]{},strategy[0xfc/4]{};
    U item[0x68/4]{0x138b33c},pointer=P(item),methods[6]{},spec[0x158/4]{P(methods)};
    U construction[0x34/4]{},root=0,task=0;
    buildcheck::Blueprint building;
    rulecatalog::Tree templates;
    stats32::Text builder{};
    skirmres::Original budget;
    static U __thiscall AsEngineer(U obj) { return obj; }
    static stats32::Text& At(U p) { return *reinterpret_cast<stats32::Text*>(p); }
    explicit Original(Scenario t) : porder::Original(Trial{t.Empty()?13:11}),q(t) {
        Word(sim+0x920)=3073;
        Word(sim+0x924)=P(rng);
        Call(0x411510,{q.Seed(),0,P(rng)});
        Word(sim+0x8f0)=P(construction);
        brain[0xd4/4]=P(strategy);
        strategy[0x4c/4]=P(brain);strategy[0x7c/4]=budget.m;strategy[0xf4/4]=3;
        auto home=q.Base();
        std::memcpy(base+0xa0/4,&home,12);
        base[0x34/4]=P(brain);base[0x3c/4]=P(manager);
        manager[0x18/4]=P(brain);
        manager[0x20/4]=P(&pointer);manager[0x24/4]=P(&pointer)+q.HasJob()*4;
        templates.Add("energy",building.data);templates.Finish(P(construction)+0x24);
        Word(building.Obj()+0x520)=Bits(q.Cost(0));
        Word(building.Obj()+0x524)=Bits(q.Cost(1));
        methods[5]=P(reinterpret_cast<void*>(AsEngineer));
        stats32::Init(At(P(spec)+8),q.JobName());
        stats32::Init(At(P(spec)+0xc8),"energy");
        stats32::Init(builder,q.Eligible()?q.Name():"other");
        spec[0x64/4]=q.Announce();spec[0x68/4]=q.Storage();
        spec[0x6c/4]=q.Limit();spec[0xb4/4]=q.Behavior();
        spec[0xbc/4]=P(&builder);spec[0xc0/4]=spec[0xc4/4]=P(&builder+1);
        spec[0xe4/4]=q.Startup();
        item[0x48/4]=P(spec);item[1]=P(brain);
        item[0x5c/4]=1;item[0x60/4]=2;item[0x40/4]=4;
        stats32::Init(At(types[0].Obj()+8),q.Name());
        Word(actor+0x880)=q.HasBase()?P(base):0;
        Word(actor+0x18c)=q.Dead()?256:0;
        Word(actor+0x738)=q.Allow()?~0u:0;
        for (U r:{0,1}) {
            Word(actor+0x690+0x84+4*r)=Bits(q.Scale(r));
            budget.Add(q.Storage(),r,.5f,-1.f);
            budget.Credit(100,q.Storage(),r);
        }
        root=Call(0xefe00e,{},{0x44});
        Check(Call(0x9008f0,{0,platoon.Obj()},{root})==root);
        platoon.At(0x100)=root;
    }
    ~Original() {
        stats32::Take(At(P(spec)+8));
        stats32::Take(At(P(spec)+0xc8));
        stats32::Take(builder);
        stats32::Take(At(types[0].Obj()+8));
    }
    void Pending(int step) {
        if (q.Busy()) Word(actor+0x884)=step?0:P(item);
        if (step && q.Killed()) Word(actor+0x18c)|=256;
        if (step && q.Expired()) {
            U link=Word(actor+4);
            while (link) {
                U next=Word(link+4);
                Word(link)=Word(link+4)=0;
                link=next;
            }
            Word(actor+4)=0;
        }
        if (step && q.LoseBase()) Word(actor+0x880)=0;
        auto pos=q.Spot(step);
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&pos,12);
    }
    void Trace() {
        Value(item[0x5c/4]);Value(item[0x60/4]);Value(strategy[0xf4/4]);
        Value(item[0x44/4]&255);Value(rng[624]);
        Value(platoon.At(0xfc)==P(base));Value(platoon.At(0xf8)==P(item));
        Value(Word(actor+0x884)==P(item));
        for (U r:{0,1}) {
            Value(CallSSE(0x954f00,{0,actor,0,0,budget.m},{r}));
            Value(CallSSE(0x955bd0,{budget.m},{q.Storage(),r}));
        }
    }
    void Close() {
        Call(0x900960,{0,root},{1});
        platoon.At(0x100)=0;
        Call(0x954dd0,{budget.m,actor});
        Check(!Word(actor+4));
    }
};
} // namespace cmdr

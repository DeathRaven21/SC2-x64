#pragma once
#include "blueprint_data.h"
#include "researchtask_fixture.h"
#include <vector>

namespace researchtask {
// Optional read-only technology catalogs from check_armyresearch.py. The plan
// follows the prerequisites in the original table. It contains no Lua source.
struct Technology {
    std::string name;
    U cost,unlock;
};
struct Progress {
    U left,tech,duration,state,pending,level,flags;
    U balance[3];
};
inline U Number(FILE* f) {
    U x;
    Verify(std::fread(&x,4,1,f)==1);
    return x;
}
inline std::vector<Technology> ReadPlan(FILE* f) {
    U n=Number(f);
    Verify(n && n<=500);
    std::vector<Technology> plan(n);
    for (auto& t:plan) {
        U size=Number(f);
        Verify(size && size<=256);
        t.name.resize(size);
        Verify(std::fread(t.name.data(),1,size,f)==size);
        t.cost=Number(f);
        t.unlock=Number(f);
        Verify(t.cost<=4096 && t.unlock<=1);
    }
    Verify(std::fgetc(f)==EOF);
    return plan;
}

template<class Driver> void Catalog(bool quick) {
    auto* f=std::fopen("researchtask.bpdat","rb");
    Verify(f!=nullptr);
    Driver d(f);
    const auto plan=ReadPlan(f);
    std::fclose(f);
    Verify(d.Count()==plan.size());
    float points=quick ? 3.5f:4096.f;
    d.StartCatalog(quick,points);
    std::vector<U> ids;
    for (const auto& item:plan) {
        U id=d.Find(item.name);
        Verify(id<plan.size());
        ids.push_back(id);
        d.Enqueue(id);
    }
    U paid=0,completed=0,unlocks=0,clock=0;
    std::string callbacks;
    for (;;) {
        Verify(++clock<=10*plan.size()+2);
        auto x=d.Step();
        Verify(x.left==plan.size()-completed);
        if (!x.left) break;
        const auto& item=plan[completed];
        Verify(x.tech==ids[completed] && x.level==1);
        Verify(x.duration==(quick?5u:0u));
        if (paid==completed) {
            callbacks+=item.name+".started/";
            points=points>item.cost ? points-item.cost:0.f;
            unlocks+=item.unlock;
            ++paid;
        }
        Verify(x.balance[0]==Bits(777.25f) && x.balance[1]==Bits(111.5f));
        Verify(x.balance[2]==Bits(points));
        Show(x.left);Show(x.tech);Show(x.duration);Show(x.state);Show(x.pending);
        Show(x.level);Show(x.flags);Show(x.balance[2]);
        if (x.state==3) {
            Verify(x.flags==2);
            callbacks+=item.name+".complete/";
            ++completed;
        } else Verify(x.state==2 && x.flags==1);
    }
    Verify(paid==plan.size() && completed==paid && callbacks==d.Callbacks());
    Verify(d.Stat(learned)==paid && d.Stat(unlocked)==unlocks);
    d.End();
    std::printf("\ncatalog %u %u %u %u %u\n",unsigned(quick),paid,unlocks,clock,U(points));
}

template<class Driver> int Catalogs() {
    Catalog<Driver>(false);
    Catalog<Driver>(true);
    return 0;
}
} // namespace researchtask

#include "orig32.h"
#include <cstring>
#include "../skirmtargets_fixture.h"

namespace attack {
struct Alert {
    U army;
    Point p;
    U expiry;
    float priority,threat;
    U air;
};
struct Target {
    Point p;
    float priority,distance,threat;
};
struct Vector {
    U proxy=0,first=0,last=0,end=0;
    ~Vector() { if (first) Call(0xefe003,{},{first}); }
};
struct Original {
    U sim[0x940/4]{},army[0x320/4]{0x137c9bc},team[14]{};
    Vector state;
    Original() { army[0x268/4]=P(sim); }
    void AlertSnapshot(TrialData q) {
        sim[0x920/4]=q.Tick();
        std::vector<Alert> rows;
        for (int j=0;j<q.Alerts();++j)
            rows.push_back({U(j),q.Spot(j),q.Expiry(j),q.Priority(j),q.Threat(j),U(j%2)});
        team[11]=P(rows.data());
        team[12]=team[13]=team[11]+32*rows.size();
        Vector copy;
        if (Call(0x977590,{0,P(army),0,0,P(&copy),P(team)})!=P(&copy)) std::abort();
        if (team[12]-team[11]!=copy.last-copy.first) std::abort();
        for (auto& row:rows) row={};
        Value((copy.last-copy.first)/32);
        for (U p=copy.first;p!=copy.last;p+=4) Value(*reinterpret_cast<U*>(p));
    }
    void Sort(TrialData q) {
        std::vector<Target> options;
        for (int j=0;j<q.Count();++j) options.push_back({q.Spot(j),q.Priority(j),q.Distance(j),q.Threat(j)});
        Vector temp;
        temp.first=P(options.data());
        temp.last=temp.end=temp.first+24*options.size();
        auto heap=options;
        Call(0x96df50,{},{temp.first,temp.last,U(q.Budget()),0});
        if (!q.Budget() && heap.size()>32) {
            U first=P(heap.data()),end=first+24*heap.size();
            Call(0x9735a0,{},{first,end,0});
            for (U last=end;last>first;last-=24) Call(0x9752f0,{},{first,last,0});
            if (std::memcmp(heap.data(),options.data(),24*heap.size())) std::abort();
        }
        Call(0x968150,{P(&state)},{P(&temp)});
        temp.first=0;
        for (auto& row:options) {
            Value(Bits(row.p.x));
            row={};
        }
        for (U p=state.first;p!=state.last;p+=24) Value(*reinterpret_cast<U*>(p));
    }
};
} // namespace attack

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return attack::Cases<attack::Original>(argc,argv);
}

#pragma once
#include "platoon_order_fixture.h"

namespace teleporter {
using namespace porder;
constexpr const char* script=R"lua(
gate={rejected=0}
function gate:OnTransportReject() self.rejected=self.rejected+1 end
local p={}
p.__index=p
function p:OnCreate(plan) assert(plan=='') end
function p:OnDestroy() end
function import(path)
    assert(path=='/lua/ai/platoon.lua')
    return {Platoon=p}
end
)lua";

struct Case {
    int t;
    int Kind() const { return t%24; }
    int Variant() const { return t/24; }
    bool Initial() const { return Variant()%2; }
    bool Absent() const { return Kind()==1; }
    bool MissingCarrier() const { return Kind()==17; }
    bool NoOrders() const { return Kind()==11; }
    bool CanLoad() const { return Kind()!=10; }
    int Type(int i) const { return i==1?5:i==0?1:(i+Variant())%6; }
    U Squad() const { return Kind()==14?0:Kind()==15?3:Kind()==16?5:Variant()%3?4:6; }
    bool Dead(int i) const { return i==1?Kind()==2:i>=2&&(i+Variant())%5==0; }
    bool Extra() const { return Kind()==12 || Kind()==13; }
    bool Follow() const { return Kind()==6 || Kind()==7; }
    bool BadRegion() const { return Kind()==8; }
    bool BadCost() const { return Kind()==9; }
    float Cooldown() const { return 13.125f+float(Variant()); }
    Point UnitPos(int i) const {
        if (!i) return {4,1,5};
        if (i==1) return {Kind()==4?129.f:Kind()==5?130.f:Follow()?26.f:Kind()==18?24.f:8.f,2.f,5};
        return {float((i*3+Variant())%11+1),float(Variant()%3),float(1+i*3)};
    }
    Point Goal() const { return {float(Variant()%9)+10.5f,-7.f,float(Variant()%4)+4.25f}; }
    int LastTick() const { return Kind()==19?0:Kind()==20?-1:Kind()==21?100:395; }
    int Phase() const { return Kind()==22?10:0; }
};

struct Cells {
    static constexpr int size=32;
    std::uint8_t region[size*size]{},cost[size*size]{};
    explicit Cells(Case c) {
        std::memset(region,c.BadRegion()?255:1,sizeof(region));
        std::memset(cost,c.BadCost()?255:7,sizeof(cost));
        if (c.Variant()%2) cost[int(c.Goal().z)*size+int(c.Goal().x)]=255;
    }
};

template<class Driver> int Cases(int n) {
    for (int t=0;t<n;++t) {
        Value(t);
        Case q{t};
        Driver d(q);
        d.Begin();
        if (q.Kind()==3) d.Kill();
        if (!d.Step()) {
            d.Step();
            if (q.Kind()==23) d.Kill();
            if (d.Step()==10 && q.Follow()) {
                d.Advance();
                d.Step();
            }
            if (d.Phase()==2 && d.Step()==10) {
                d.Step();
                d.Step();
            }
        }
        d.Report();
        d.Release();
        d.Report();
        d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace teleporter

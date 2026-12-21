#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"

namespace armyecon {
using anires::U;
using anires::Check;
using floats::Bits;
constexpr U armies=6,requests=12;
constexpr const char* keys[]={
    "Economy_TotalProduced_Mass",
    "Economy_TotalProduced_Energy",
    "Economy_TotalConsumed_Mass",
    "Economy_TotalConsumed_Energy",
    "Economy_Income_Mass",
    "Economy_Income_Energy",
    "Economy_Output_Mass",
    "Economy_Output_Energy",
    "Economy_Stored_Mass",
    "Economy_Stored_Energy",
    "Economy_MaxStorage_Mass",
    "Economy_MaxStorage_Energy",
    "Economy_Reclaimed_Mass",
    "Economy_Reclaimed_Energy",
    "Economy_Shared_Mass",
    "Economy_Shared_Energy",
    "Economy_Trend_Mass",
    "Economy_Trend_Energy",
    "Economy_Ratio_Mass",
    "Economy_Ratio_Energy",
    "Economy_PeakStorage_Mass",
    "Economy_PeakStorage_Energy",
    "Economy_AccumExcess_Energy",
    "Economy_AccumExcess_Mass",
    "Economy_TotalProduced_Research",
    "Economy_Income_Research"
};
struct Value {
    float v[3]{};
};
struct Account {
    std::uint64_t limits[3]{};
    Value stored,reclaimed,given,recorded;
};
struct Case {
    Account initial[armies];
    U owner,members,count;
    bool sharing,record;
    float bonus[2];
    Value demand[requests],funds[requests],nextGiven,nextRecorded;
    Case(U n,floats::Random& r) {
        auto amount=[&]{return float(r.Next()%600)/13.7f;};
        owner=n%armies;
        members=n%4==0 ? 63 : (n%4==1 ? 0 : r.Next()%64);
        sharing=n%5!=2;
        record=bool(n%2);
        count=n%(requests+1);
        bonus[0]=n%3!=0 ? 1.f : 0.f;
        bonus[1]=n%4==0 ? 0.f : (n%4==1 ? -.125f : .2f);
        for (U a=0;a<armies;++a) {
            auto& t=initial[a];
            for (U i=0;i<3;++i) {
                t.limits[i]=n%11==0 ? 0 : 20+r.Next()%160;
                if ((n+a+i)%17==0) t.limits[i]=(std::uint64_t(r.Next()|0x80000000u)<<32)|r.Next();
                if ((n+a+i)%23==0) t.limits[i]=0x8000008000000001ull;
                t.stored.v[i]=n%7 ? amount() : 0.f;
                if (n%8==0 && a!=owner && i==0) t.stored.v[i]=float(t.limits[i])+2;
                t.reclaimed.v[i]=amount();
                t.given.v[i]=amount()*(n%4==0 ? 50.f : 1.f);
                t.recorded.v[i]=amount();
            }
        }
        for (U a=0;a<count;++a) {
            U mask=n%7==0 ? 1u<<(a%3) : n%7==1 ? 7 : r.Next()%8;
            for (U i=0;i<3;++i) {
                demand[a].v[i]=mask&(1u<<i) ? amount() : 0.f;
                funds[a].v[i]=r.Next()%3==0 ? amount()*.7f : 0.f;
            }
        }
        for (U i=0;i<3;++i) {
            nextGiven.v[i]=n%9 ? amount() : 0.f;
            nextRecorded.v[i]=amount();
        }
    }
};
inline void Show(U u) { floats::Print(u); }
template<class Host>
int Cases(int argc,char** argv) {
    floats::Random r{0x8a3530};
    for (int i=0,n=argc>1 ? std::atoi(argv[1]) : 1024;i<n;++i) {
        anires::sequence=i;
        Case c(i,r);
        Host h(c);
        Show(i);
        h.Members(c);
        for (U tick=0;tick<2;++tick) {
            h.Tick(c,tick);
            std::puts("");
        }
        h.Extra(c);
        std::puts("");
    }
    return 0;
}
} // namespace armyecon

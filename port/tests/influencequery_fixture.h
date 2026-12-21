#pragma once
#include "influence_fixture.h"
#include <vector>

namespace influence {
struct Sample {
    Point position;
    S value;
    int type;
};
static_assert(sizeof(Sample)==20);

inline void ShowSample(Sample s) {
    Show(Bits(s.position.x));Show(Bits(s.position.y));Show(Bits(s.position.z));
    Show(s.value);Show(s.type);
}

template<class Driver> int Queries(U n) {
    U seed=0x6781c005;
    auto next=[&]{ seed=seed*1664525+1013904223;return seed>>3; };
    for (U t=0;t<n;) {
        int cols=1+int(next()%14),rows=1+int(next()%13);
        int count=1+int(next()%6);
        if (!t) { cols=14;rows=13;count=5; }
        int w=cols*32,h=rows*32;
        Driver d(w,h,count);
        for (int a=0;a<count;++a) d.Add(a,(a&1) ? 1:2);
        for (int i=0;i<cols*rows;++i) for (int a=0;a<count;++a) {
            auto scores=d.ScoresAt(i,a);
            for (int j=0;j<10;++j) {
                int kind=int(t/16)%5;
                S observed=S(next()),assigned=S(next());
                if (kind==0) { observed=S(next()%6+1);assigned=2; }
                if (kind==1) { observed=S(-1-int(next()%12));assigned=-1; }
                if (kind==2) { observed=S((i+a)%4);assigned=S(next()%3); }
                if (kind==3) { observed=S(next()%150);assigned=S(15-int(next()%60)); }
                scores.observed[j]=observed;
                scores.assigned[j]=assigned;
            }
        }
        auto randomPoint=[&]{
            return Point{float(int(next()%(w+47))-23)+.5f,float(int(next()%120)-60),float(int(next()%(h+47))-23)};
        };
        d.Start(randomPoint());
        for (int trial=0;trial<16 && t<n;++trial,++t) {
            auto p=randomPoint(),to=randomPoint();
            if (trial%5==0) { p={16,3,16};to={float(w-16),0,float(h-16)}; }
            if (trial%5==1) { p={float(w-16),0,float(h-16)};to={16,0,16}; }
            if (trial%5==2) to=p;
            if (trial==8) d.Restrict({w/4,h/4,w-w/4,h-h/4});
            int type=int(t%11),army=t%4==0 ? -1:int(next()%count);
            bool limit=t&2;
            int ring=trial==0 ? 17 : trial%4==1 ? 0 : trial%7==0 ? -1 : int(next()%4);
            float radius=trial%4==0 ? 1000.f:trial%4==1 ? 0.f:float(int(next()%300)-42);
            int relation=trial%4==0 ? 2:trial%3;
            Show(t);
            Show(d.Alliance(p,ring,limit,type,relation));
            Show(d.Between(p,to,limit,type,army));
            ShowSample(d.Highest(0,p,radius,ring,limit,type,army));
            ShowSample(d.Highest(1,p,radius,ring,limit,type,relation));
            ShowSample(d.Highest(2,p,radius,ring,limit,type,army));
            ShowSample(d.Highest(3,p,radius,ring,limit,0,army));
            d.Around(p,ring,limit,type,army,trial%4==2);
            std::puts("");
        }
    }
    for (int count:{2,31,32,33,47,64,133}) for (int budget:{0,1,count}) {
        std::vector<Sample> values;
        for (int i=0;i<count;++i) values.push_back({{float(i),2,3},S(int(next()%21)-10),i});
        Driver::Insert(values);
        Driver::Sort(values,budget);
        for (auto& v:values) { Show(v.value);Show(v.type); }
        std::puts("");
    }
    return 0;
}
} // namespace influence

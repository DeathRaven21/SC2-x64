#pragma once
#include "influencequery_fixture.h"

namespace skirmalert {
using namespace influence;
constexpr unsigned side=320;
constexpr const char* names[]={"INITIAL","BRAVO","initial"};
struct Trial {
    U i;
    U Count() const { return i%48u==0 ? 0u:1u+i%3; }
    bool Active(U j) const { return j==0 ? i%17u!=0:(i>>j)%4!=0; }
    Point Base(U j) const {
        if (j==0) return {144,20,144};
        if (j==1) return {16,-200,316};
        return {160,0,160};
    }
    U Tick() const { return i%13==0 ? ~0u-120u:i*37; }
};
template<class Driver> int Run(int argc,char** argv) {
    U seed=0x961100;
    auto next=[&] { seed=1664525*seed+1013904223;return seed>>7; };
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Trial t{i};
        Driver d(t);
        U tick=t.Tick();
        for (U k=0;k<6;++k)
            d.Alert(tick-151+k,Point{float(i),float(k),52},float(i)-k,float(k)*.25f,k&1);
        d.Print();
        d.Prune(tick);
        d.Print();
        for (U j=0;j<t.Count();++j) {
            auto index=d.Index(t.Base(j));
            auto score=d.ScoresAt(index,1);
            score.observed[9]=i%19 ? -S(20+next()%95):0;
            score.observed[5]=i%7 ? -20:0;
            score.observed[6]=i%9 ? -20:0;
            d.ScoresAt(index,0).assigned[6]=i%5 ? 0:-10;
            if (i%4==1) d.ScoresAt(index,2).observed[4]=S(25+i%5);
            if (i%4==2) d.ScoresAt(index,2).observed[3]=S(25+i%5);
            if (i%4==3) d.ScoresAt(index,2).observed[2]=S(50+i%5);
        }
        if (i%4==0 || i%11==0) {
            for (U j=0;j<100;++j) {
                for (U ch=2;ch<=4;++ch) {
                    auto score=d.ScoresAt(j,2);
                    score.observed[ch]=i%23==0 ? S(next()):S(next()%17);
                    d.ScoresAt(j,3).assigned[ch]=S(next()%3);
                }
            }
        }
        d.Survey();
        d.Print();
        d.Prune(tick+149);
        d.Print();
        d.Prune(tick+150);
        d.Print();
        std::vector<Sample> samples;
        U length=next()%93;
        for (U k=0;k<length;++k) {
            Point p{float(next()%8),float(next()%19),float(next()%7)};
            samples.push_back({p,S(k),int(3+next()%3)});
        }
        d.Sort(samples,{3,8,4},i%3 ? int(length):0);
        std::puts("");
    }
    return 0;
}
} // namespace skirmalert

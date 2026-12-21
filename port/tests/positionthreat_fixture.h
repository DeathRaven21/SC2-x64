#pragma once
#include "influence_fixture.h"
#include <vector>

namespace positionthreat {
using namespace influence;
struct Rule {
    bool path,minimum;
    int threshold,type,ring;
    Point origin;
};
template<class Driver>
int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    Driver d;
    for (U i=0;i<16;++i) for (U j=0;j<4;++j) {
        auto scores=d.ScoresAt(i,j);
        for (U k=0;k<10;++k) {
            scores.observed[k]=S((i*83+k*229+j*617)%1800-900);
            scores.assigned[k]=S((i+k+j)%71);
        }
    }
    for (U i=0;i<n;++i) {
        int ring=i%4,type=i%11;
        bool path=(i/4)%2;
        Point origin=d.Center((i*7+2)%16);
        std::vector<Point> candidates;
        for (U j=0;j<=i%16;++j) candidates.push_back(d.Center((i*13+j*7)%16));
        int value=d.Value(origin,candidates[0],path,type,ring);
        int delta=int(i%5)-2;
        d.Begin(candidates);
        for (bool min:{i%2==0,i%2!=0}) {
            Rule r{path,min,value+delta,type,ring,origin};
            d.Add(r);
            auto p=d.First();
            std::printf("%x.%x ",Bits(p.x),Bits(p.z));
            delta+=min ? 100:-100;
        }
        std::puts("");
    }
    return 0;
}
} // namespace positionthreat

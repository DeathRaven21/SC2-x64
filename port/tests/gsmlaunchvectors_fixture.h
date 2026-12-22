#pragma once
#include "gsmplayer_fixture.h"
#include <vector>

namespace launchvectors {
using gsmplayer::Check;
using gsmplayer::U;
constexpr U maxEntries=15;
struct Step {
    U trial,n;
    U Seed() const { return trial*17+n; }
    U At() const {
        return Seed()%3==0?n:Seed()%3==1?0:gsmplayer::Bits(Seed(),11)%(n+1);
    }
    bool Alias() const { return n && ((trial+n)%5==0 || trial%7==4); }
    U From() const { return gsmplayer::Bits(Seed(),19)%n; }
    std::string Name() const { return gsmplayer::Name(Seed(),3); }
    std::string ScenarioName() const { return Seed()%7?gsmplayer::Name(Seed(),12):std::string{}; }
    U Count() const { return Seed()%6; }
    U Player(U k) const { return gsmplayer::Bits(Seed(),k+21); }
    bool Human() const { return Seed()&1; }
    U Next() const { return Count()?Seed()/11%Count():0; }
    bool Empty() const { return Seed()%9==3; }
};
inline void Sizes(U a,U b,U c) { std::printf(" %u.%u.%u",a,b,c); }
inline void Item(U n,U capacity,U cursor,bool human,U marker) {
    std::printf(" %u/%u.%u.%d.%u",n,capacity,cursor,human,marker);
}
template<class Vectors> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U t=0;t<count;++t) {
        Vectors data;
        std::printf("%u",t);
        std::vector<Step> order;
        for (U j=0;j<t%maxEntries+1;++j) {
            Step s{t,j};
            Step copy=s.Alias()?order[s.From()]:s;
            data.Insert(s);
            order.insert(order.begin()+s.At(),copy);
        }
        std::printf(" final");
        for (U j=0;j<order.size();++j) data.Read(j,order[j]);
        std::puts("");
    }
    Vectors::Limits();
    return 0;
}
} // namespace launchvectors

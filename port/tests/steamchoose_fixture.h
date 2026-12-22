#pragma once
#include "steamowner_fixture.h"
#include "gsmgame_fixture.h"
#include <limits>

namespace steamchoose {
using namespace steamowner;
struct Case : Trial {
    U count() const { return index%11; }
    bool ranked() const { return index%4!=1; }
    U rating() const { return index%13==0?U(-200):U(Key(14)%2700); }
    float range() const { return float(Key(7)%1000)+0.25f; }
    Id lobby(U i) const {
        if (index%5==2) return (Key(15)&0xffffffff00000000ULL)|U(200+i);
        if (index%7==4) i=i%2;
        return Key(i+8);
    }
    Id local() const {
        if (index%5==2) return lobby(index/5%11);
        return index%3?0:Key(52);
    }
    bool reject(U i) const { return index%17==2 || Key(42+i)%5==3; }
    std::string name(U i) const { return "candidate game no. "+std::to_string(i); }
    void values(U i,float& low,float& high,float& average) const {
        const float center=float(int(rating()));
        low=center-27.5f;
        high=center+18;
        average=center;
        switch ((i+index/3)%13) {
        case 0: average+=range()+2;break;
        case 1: average-=range()+2;break;
        case 2: average+=range();break;
        case 3: average-=range();break;
        case 4: low=center+0.5f;break;
        case 5: high=center-0.5f;break;
        case 6: low=high=center;break;
        case 7: low=0;high=center+99999;break;
        case 8: low=0;high=center+99998;break;
        case 9: low=0;high=center+100000;break;
        case 10: low=std::numeric_limits<float>::quiet_NaN();break;
        case 11: average=std::numeric_limits<float>::quiet_NaN();break;
        }
    }
    static void Entry(Id id,U players,const std::string& name) {
        std::printf(" %llx.%u.%s",static_cast<unsigned long long>(id),players,name.c_str());
    }
    static void Result(U state,U left) { std::printf(" progress%u.%u",state,left); }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Case c{{i}};
        std::printf("%u",i);
        {
            Host host(c);
            host.Exercise();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamchoose

#pragma once
#include "aniresource_fixture.h"
#include <cstring>

namespace cmdgroups {
using anires::Check;
using anires::U;
using B=std::uint8_t;
constexpr U count=8,slots=12,width=9,height=8;
struct Cell { std::int16_t x,z; };
inline U Pack(Cell p) { return std::uint16_t(p.x)|(U(std::uint16_t(p.z))<<16); }
inline void Show(U n) { std::printf("%u ",n); }
struct Member {
    U queue,tag,group,layer,mask;
    bool agent,flag,attack,enabled;
    Cell cell;
};
struct Data {
    Member members[count]{};
    U n,type;
    bool formed,queued,checks,water;
    Cell target;
    B zones[3][width*height]{};
    explicit Data(U i) {
        U seed=0xaa0031u*(i+1);
        auto rand=[&](U limit) { seed=seed*1664525u+1013904223u;return (seed>>8)%limit; };
        auto pos=[&] { return Cell{std::int16_t(int(rand(15))-4),std::int16_t(int(rand(16))-3)}; };
        n=1+rand(count);
        type=i%3==0 ? 20:i%3==1 ? 37:4;
        formed=rand(7)==0;queued=rand(2);checks=rand(4)!=0;water=rand(3)==0;
        target=pos();
        for (auto& layer:zones)
            for (auto& cell:layer) cell=rand(7) ? B(rand(2)):B(255);
        for (auto& m:members) {
            m.queue=rand(3);m.tag=rand(6);m.group=rand(3);
            m.layer=rand(3)?1:4;
            m.agent=rand(6)!=0;m.flag=rand(2);m.attack=rand(3)!=0;
            m.mask=rand(8);m.enabled=rand(2);m.cell=pos();
        }
        switch (i%9) {
        case 0: // matching group, pending queue and fresh flag variants
            n=3;formed=false;
            for (auto& m:members) {
                m.agent=true;m.group=1;m.tag=1;m.queue=(i&1)?1:2;m.flag=false;
            }
            break;
        case 1:
            n=7;formed=false;type=20;
            for (auto& m:members) {
                m.agent=m.attack=m.flag=m.enabled=true;m.mask=1;m.queue=2;
            }
            break;
        case 2:case 3:
            n=8;formed=false;
            for (U j=0;j<n;++j) {
                auto& m=members[j];
                m.agent=true;m.tag=j%(i%9==2 ? 3:2);m.flag=false;
                m.queue=1;
            }
            break;
        case 4:
            n=6;formed=true;members[0].group=0;members[0].agent=true;
            for (auto& m:members) m.tag=3;
            break;
        default: break;
        }
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver::Init();
    U rounds=argc>1 ? U(std::atoi(argv[1])):2048;
    for (U i=0;i<rounds;++i) {
        anires::sequence=i;
        Data d(i);
        Driver test(d);
        test.Probe(d);
        test.Plan();
        test.Dump();
        test.Plan();
        test.Dump();
        test.Leave();
        test.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace cmdgroups

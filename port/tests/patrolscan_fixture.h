#pragma once
#include "float_fixture.h"

namespace patrolscan {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf(" %x",n); }
constexpr U count=9;
struct Vec { float x,y,z; };
struct Item {
    Vec p;
    U state,army,priority;
    float hp,maximum;
    bool dead,air,moving,built,noEngineer;
};
struct Data {
    bool aggressive,rush,command,subcommand;
    U capabilities,skip,reclaimable;
    Vec center{30,2,30};
    float radius,limit;
    Item items[count]{};
    explicit Data(U n) {
        U seed=n*2654435761u;
        auto pick=[&](U max) { return ((seed=seed*1664525u+1013904223u)>>10)%max; };
        aggressive=n%3==1;command=n%7==1;subcommand=n%11==1;
        capabilities=(pick(4)?0x40u:0)|(pick(4)?0x400000u:0);
        radius=6+pick(21);
        rush=n%3==2;limit=4+pick(17);
        skip=pick(8);
        reclaimable=pick(1024);
        for (auto& item:items) {
            item.p={16+pick(29)*1.f,1+pick(5)*1.f,14+pick(33)*1.f};
            item.hp=pick(105);item.maximum=100;
            item.army=pick(3);
            item.dead=pick(8)==0;
            item.air=pick(5)==0;
            item.built=pick(6)==0;
            item.noEngineer=pick(2);
            item.priority=pick(54000);
            item.state=pick(3)==1?1u<<pick(21):0;
            item.moving=pick(2);
        }
        if (n%4==0) {
            Item& i=items[0];i.p={30,2,32};i.state=0;i.army=0;
            i.hp=89+n%8;i.maximum=100;i.dead=false;i.built=false;
        }
        if (n%5==0) {
            items[1].state=1u<<(n%2?15:17);
            items[2].state=1u<<2;
        }
        if (n%6==0) items[3].p.x=0;
        if (n%9==0) {
            items[5].hp=items[5].maximum=0;
            items[5].built=true;
        }
        if (n%10==0) {
            items[6].p={31,2,30};
            items[7].p={30,2,31};
            items[8].p={29,2,30};
            reclaimable|=0x380;
            skip=0;
        }
    }
    U Mask(const char* key) const {
        if (!std::strcmp(key,"PATROLHELPER")) return 1;
        if (!std::strcmp(key,"COMMAND")) return command;
        if (!std::strcmp(key,"SUBCOMMANDER")) return subcommand;
        if (!std::strcmp(key,"RECLAIMABLE")) return reclaimable;
        if (!std::strcmp(key,"MOBILE")) return 0;
        std::abort();
    }
};
template<class T> int Cases(int argc,char** argv) {
    T::Init();
    int n=argc>1?std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) {
        Data d(i);
        std::printf("%d",i);
        T test(d);
        for (U j=0;j<3;++j) if (d.skip&(1u<<j)) test.Insert(8-j);
        test.Scan(d.center);
        test.Interrupt();
        test.Scan(d.center);
        test.Insert(i%count);
        test.Insert(i%count);
        for (U j=0;j<count;++j) test.Insert((5*j+1)%count);
        test.State();
        std::puts("");
    }
    T::Finish();
    return 0;
}
} // namespace patrolscan

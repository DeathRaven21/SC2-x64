#pragma once
#include "influence_fixture.h"

namespace influencearchive {
using namespace influence;

struct Scenario {
    U i;
    U Mode() const { return i%5; } // owned, typed map, direct map, legacy grid, current grid
    bool GridOnly() const { return Mode()>=3; }
    bool Legacy() const { return Mode()==3; }
    U Width() const { return GridOnly() ? 1:i/5%4; }
    U Height() const { return GridOnly() ? 1:i%3+1; }
    U Count() const { return Width()*Height(); }
    U Armies() const { return i/4%4; }
    U Seed(U n) const { return 0x51efa093u+i*718109u+n*298421u; }
    U Contacts(U cell) const { return Seed(cell)%5; }
    U Id(U cell,U k) const { return (Seed(7*cell+k)<<11)|k; }
    U CellSize() const { return 16u<<(i%3); }
    bool HasOwner() const { return i&4; }

    void Fill(Scores c,U cell,U army,bool reading) const {
        for (U j=0;j<10;++j) {
            U seed=Seed(10*(cell*4+army)+j);
            S observed=S(seed);
            S assigned=S(seed>>8);
            float decay=float(int(seed))*0x1p-29f;
            if (j==0 && i%7==0) {
                const U u=0x7f800018;
                std::memcpy(&decay,&u,4);
            }
            if (reading) {
                Require(c.observed[j]==observed);
                if (Legacy()) {
                    Require(c.assigned[j]==321 && c.decay[j]==-123.f);
                } else {
                    Require(c.assigned[j]==assigned);
                    U expected=Bits(decay);
                    if (expected==0x7f800018) expected|=0x400000;
                    Require(Bits(c.decay[j])==expected);
                }
            } else {
                c.observed[j]=observed;
                c.assigned[j]=assigned;
                c.decay[j]=decay;
            }
        }
    }
    void Preset(Scores c) const {
        for (U j=0;j<10;++j) { c.assigned[j]=321; c.decay[j]=-123.f; }
    }
    struct Contact {
        U id;
        bool owner;
        Point position;
        bool blueprint;
        U layer;
        bool identified;
        float scale;
        U ticks;
    };
    Contact Get(U id) const {
        return {id,bool(id&1),{float(id>>17),-float(id>>24),float(id>>20)},
                bool(id&2),id%8,bool(id&0x4000),float(id%15)/8.f,id^0x51515151};
    }
};

template<class Driver> int Cases(U n,const char* path) {
    Driver::Register();
    auto* f=std::fopen(path,"w+b");
    Require(f);
    for (U i=0;i<n;++i) {
        Driver driver;
        Scenario s{i};
        std::rewind(f);
        driver.Write(f,s);
        auto size=std::ftell(f);
        Require(size>0);
        std::rewind(f);
        for (long j=0;j<size;++j) std::printf("%02x",std::fgetc(f));
        std::putchar(' ');
        std::rewind(f);
        driver.Read(f,s);
        Require(std::ftell(f)==size);
        std::putchar('\n');
    }
#ifdef _WIN64
    Driver::Invalid(f);
#endif
    std::fclose(f);
    std::remove(path);
    Driver::Finish();
    return 0;
}
} // namespace influencearchive

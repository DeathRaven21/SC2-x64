#pragma once
#include "skirmres_fixture.h"
#include <cmath>
#include <string>

namespace skirmfactory {
using skirmres::U;
using skirmres::Bits;
using skirmres::Value;
constexpr const char* names[]{"bot","plane","bombers_of_the_second_generation","tank"};
// Each supplied factory option contains one name and count. Keep this
// inert input separate from the generated unequal-length cases.
struct Supplied {
    U choices=0,storage=0;
    struct Entry {
        char name[48]{};
        int count=0;
        float mass=0,energy=0;
    } units[5];
    void Read() {
        skirmres::Check(std::scanf("%u%u",&choices,&storage)==2 && choices>0 && choices<=5 && storage<10);
        for (U i=0;i<choices;++i) {
            auto& u=units[i];
            skirmres::Check(std::scanf("%47s%d%f%f",u.name,&u.count,&u.mass,&u.energy)==4 &&
                            u.count>=1 && u.count<=16 && std::isfinite(u.mass) && std::isfinite(u.energy));
        }
    }
};
struct Case {
    U i;
    const Supplied* data=nullptr;
    U Types() const { return data ? data->choices:4; }
    const char* Name(U j) const { return data ? data->units[j].name:names[j]; }
    U Id(const char* key) const {
        for (U j=0;j<Types();++j) if (std::strcmp(Name(j),key)==0) return j;
        std::abort();
    }
    bool Missing() const { return !data && i%19==6; }
    U Choices() const { return data ? data->choices:(i%41 ? 1+i%4:0); }
    // In the x86 routine the random slot supplies the length, but the
    // selected candidate supplies the values. Nondecreasing lengths allow
    // different indices to be compared without leaving valid storage.
    U Size(U j) const { return data ? 1:(i%7==2 ? j:1+(i%3 ? j:0)); }
    U Entry(U j,U k) const { return data ? j:(i+j+3*k)%4; }
    int Count(U j,U k) const { return data ? data->units[j].count:int((i*3+7*j+k)%6)-1; }
    U Storage() const { return data ? data->storage:(i/3)%10; }
    // "All" reads the sum of the real buckets. Fund slush instead of
    // creating an artificial "All" balance in the supplied data cases.
    U Deposit() const { return data && Storage()==9 ? 8:Storage(); }
    bool Announce() const { return !data && i%3==1; }
    bool Alternate() const { return i%2; }
    bool Builder() const { return data || i%31!=1; }
    U Seed() const { return i*48766891u+0x12389ef0u; }
    U Tick() const { return 200+i*5; }
    float Balance(U base,U resource) const {
        if (data) {
            if (i%4==0 || i%4==1) return 1000000.f;
            if (i%4==2) return resource ? 80.f:300.f;
            return 0.f;
        }
        return i%11==0 ? 1000.f:float((i+base*3+7*resource)%19)*1.43f;
    }
    float Cost(U entry,U resource) const {
        if (data) return resource ? data->units[entry].mass:data->units[entry].energy;
        return float((i*3+5*entry+9*resource)%23)*.28125f;
    }
    float Scale(U resource) const { return data ? 1.f:float((i*7+3*resource)%12)*.3125f; }
    bool Allowed(U j) const { return data || (i+j*5)%9!=0; }
    bool Buildable(U j) const { return data || (i+j)%11!=2; }
    bool Restricted(U j) const { return data ? (i%4==1 && j==0):(i+j)%31==7; }
};
template<class Driver> int Cases(int argc,char** argv) {
    bool supplied=argc>1 && !std::strcmp(argv[1],"--input");
    U n=argc>1 ? std::atoi(argv[1]):768;
    Supplied row;
    if (supplied) skirmres::Check(std::scanf("%u",&n)==1 && n && n<=10000);
    for (U i=0;i<n;++i) {
        if (supplied) row.Read();
        Case c{i,supplied ? &row:nullptr};
        Driver f(c);
        Value(f.Can());
        f.Lookup();
        if (!c.Missing()) f.Perform();
        f.Lookup();
        f.Dump();
        std::putchar('\n');
    }
    return 0;
}
}

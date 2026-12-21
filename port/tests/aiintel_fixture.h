#pragma once
#include <initializer_list>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

namespace aiintel {
using U=std::uint32_t;
inline void Require(bool ok,int line=__builtin_LINE()) { if (!ok) {std::fprintf(stderr,"failure %d\n",line);std::abort();} }
struct Trial {
    U i;
    U Count() const { return (i/8)%5; }
    U Tick() const {
        constexpr U ticks[]{0,24,0xfffffffe,4,67,512,0x80000000,18};
        return ticks[(i/5)%8];
    }
    U Visible() const { return (i&3)|((i&4)<<1); }
    U Age() const { return (i/2)%8; }
    U Start(U j) const { return Tick()-Age()+j; }
    float X(U j) const { return float(int(i)-400)*.125f+float(j); }
    float Z(U j) const { return -float(j)*4.125f; }
};
struct Probe {
    Trial t{};
    mutable U count=0;
    U Query(float x,float y,float z,U mask) const {
        U j=count/3;
        Require(x==t.X(j) && y==42.f && z==t.Z(j));
        constexpr U masks[]{1,2,8};
        Require(masks[count++%3]==mask);
        return t.Visible()&mask;
    }
};

template<class Driver> int Cases(int n,const char* path) {
    Driver::Register();
    {
        Driver d;
        FILE* f=std::fopen(path,"w+b");
        Require(f);
        for (int i=0;i<n;++i) {
            Trial t{U(i)};
            d.Init(t);
            for (U j=0;j<t.Count();++j) d.Refresh(j,t);
            Require(d.count==3*t.Count());
            for (U threshold:{0u,1u,2u,t.Age(),t.Age()+1u,0xffffffffu})
                std::printf("%d",d.Need(threshold));
            std::rewind(f);
            d.Write(f);
            long length=std::ftell(f);
            Require(length>=long(24*t.Count()) && length<=long(256*t.Count()));
            std::rewind(f);
            for (long k=0;k<length;++k) std::printf("%02x",std::fgetc(f));
            std::rewind(f);
            d.Restore(f);
            for (U threshold:{t.Age(),t.Age()+1u,0xffffffffu})
                std::printf("%d",d.Need(threshold));
            std::puts("");
        }
        std::fclose(f);
        std::remove(path);
    }
    Driver::Finish();
    return 0;
}
} // namespace aiintel

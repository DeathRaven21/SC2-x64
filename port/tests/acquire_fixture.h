#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace acquire {
using U=std::uint32_t;
constexpr U nUnits=5,count=7;
constexpr U Id(U i) { return i+0x123; }
inline void Show(U x) { std::printf("%x,",unsigned(x)); }
inline void Check(bool ok,int line=__builtin_LINE()) { if (!ok) { std::fprintf(stderr,"acquire assertion at %d\n",line);std::abort(); } }
inline U Category(const char* name) {
    const char* names[]{"FACTORY","RECLAIMABLE","POD","MOBILE"};
    for (U i=0;i<4;++i) if (!std::strcmp(names[i],name)) { Show(0xc0+i);return i; }
    std::fprintf(stderr,"category %s\n",name);std::abort();
}
inline U Bits(float x) { U u;std::memcpy(&u,&x,4);return u; }
struct Data {
    unsigned k;
    U token=0,flags=0,categories[4]{},team[nUnits]{},caps=0;
    U bits[nUnits]{},weights[nUnits]{};
    float delay=0,reach=0,pos[count][3]{},size[nUnits][2]{},hp[nUnits][2]{};
    bool attached=false,dying=false,stopped=false,enemy=false,canLoad=false;
    explicit Data(U n) : k(n) {
        token=n*1847+91;
        auto next=[&](){ token=1664525*token+1013904223;return token>>8; };
        flags=next();
        float times[]{.01f,.1f,3.f,-2.f,2.2f,2.201f,0,std::numeric_limits<float>::infinity(),
                      std::numeric_limits<float>::quiet_NaN(),.11f};
        delay=times[n%10];reach=float(5+next()%10);
        caps=n%13==0?0:n%13==1?0x40:n%13==2?0x400000:0x400040;
        categories[0]=next();categories[1]=next()|0x20;categories[2]=next();categories[3]=next();
        attached=n%67==0;dying=n%31==0;stopped=n%17==0;enemy=n%7==0;canLoad=n%11!=0;
        for (U i=0;i<count;++i) {
            auto& p=pos[i];p[0]=float(20+next()%24);p[1]=float(next()%8);p[2]=float(20+next()%24);
            if (i==0) p[0]=p[2]=32;
            if (i>=nUnits) {
                p[0]=float(32+i-nUnits);p[2]=float(32+(i==nUnits?1:2));
                continue;
            }
            size[i][0]=float(next()%6);size[i][1]=float(next()%6);
            hp[i][0]=float(next()%101);hp[i][1]=100;
            weights[i]=next()%800;bits[i]=next() & next();
            team[i]=next()%2;
            if (n%16==2) { hp[i][0]=50;weights[i]=100;bits[i]=0; }
            if (n%16==3) { hp[i][0]=0;hp[i][1]=0; }
            if (n%16==4) weights[i]|=0x80000000u;
            if (n%16==5) { hp[i][0]=75;weights[i]=0;bits[i]=0; }
            if (n%16==6 && i) p[0]=66;
            if (n%16==7 && i) { p[0]=34;p[2]=32;bits[i]=0;team[i]=0; }
        }
        team[0]=0;
    }
    bool Bit(U i) const { return (flags>>i)&1; }
    bool Has(U i,U bit) const { return (bits[i]>>bit)&1; }
    bool Healthy(U pass) const { return (k%4==1 && !pass) || (k%4==2 && pass); }
    const char* Scripts() const {
        return k%3==0 ? "one={AssociatedBP=2};two={AssociatedBP='A/B'}" :
               k%3==1 ? "one={AssociatedBP='A\\\\B'};two={}" :
                         "one={AssociatedBP='A/B'};two={AssociatedBP='missing'}";
    }
};
template<class Fixture> int Cases(int argc,char** argv) {
    Fixture::Init();
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Data d(i);Fixture f(d);
        f.Survey();
        f.Tick(0);f.Tick(1);
        f.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace acquire

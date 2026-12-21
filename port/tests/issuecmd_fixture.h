#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace issuecmd {
using U=std::uint32_t;
constexpr U count=7,passenger=6,seedId=0x4112;
inline void Check(bool b) { if (!b) std::abort(); }
inline void Show(U x) { std::printf("%x ",unsigned(x)); }
inline unsigned Category(const char* name) {
    const char* list[]{"TRANSPORTATION","AIRSTAGINGPLATFORM","TELEPORTATION","PARALLELBUILDER"};
    for (unsigned i=0;i<4;++i) if (!std::strcmp(name,list[i])) { Show(0xa00+i);return i; }
    std::abort();
}
inline U Id(U i) { return i+0x1001; }
inline U Ordinal(U i) { return 32+i; }
struct Data {
    U type,number,insert,registered,mask[4],allowed,accept,absent,idle,motion,blocked,building,dead,states;
    U sizes[count]{};
    bool clear,alternate;
    float x[count]{},z[count]{};
    explicit Data(U n) {
        alternate=(n%2)!=0;
        n/=2;
        U a=n*32471u+987654u;
        auto next=[&](){ a=1664525*a+1013904223;return a>>10; };
        type=n%6<3 ? 25 : n%6==3 ? 1 : 2;
        number=n%3 ? ~0u : 0x1200000u+n;
        insert=next()%5==0 ? 0x1234 : next()%4==0 ? seedId : 0xff000018u;
        registered=n%19!=0;
        for (auto& x:mask) x=next();
        allowed=next();
        accept=next();absent=next()&next()&next();
        idle=next();motion=n%13!=0;blocked=next()&next();
        building=next()&next();dead=next()&next();states=next();
        clear=(next()&1)!=0;
        if (alternate && type==1) absent=0;
        for (U i=0;i<count;++i) {
            sizes[i]=(idle>>i)&1 ? 0 : 1;
            x[i]=float(int(next()%17)-8);
            z[i]=float(int(next()%17)-8);
        }
        if (n%6==4) { sizes[0]=500;sizes[1]=501; }
        if (n%6==0) {
            absent=dead=building=blocked=0;
            mask[0]=0;mask[1]=1;mask[2]=2;
            allowed=3;accept=~0u;
            sizes[0]=1;sizes[1]=0;
            x[passenger]=z[passenger]=z[0]=z[1]=0;
            x[0]=4;x[1]=n%18==0 ? 8 : n%18==6 ? 7.9f : 8.1f;
            if (n%60==0) x[0]=x[1]=std::numeric_limits<float>::infinity();
            if (n%60==6) x[0]=std::numeric_limits<float>::quiet_NaN();
        }
    }
    bool Accept(U id,bool flag,U typeIn) const {
        Check(flag==clear && typeIn==type && id>=Id(0) && id<=Id(passenger));
        Show(id);return (accept>>(id-Id(0)))&1;
    }
};
template<class Test> int Cases(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]) : 512;
    for (int i=0;i<n;++i) {
        Show(i);Data d(i);
        Test state(d);
        state.Run();
        std::puts("");
    }
    return 0;
}
} // namespace issuecmd

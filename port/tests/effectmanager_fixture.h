#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace emgr {
using U=unsigned;
inline void Require(bool ok) { if (!ok) std::abort(); }
inline U Lookup(const char* name) {
    std::printf(" [%s]",name);
    return *name=='m'?8:U(*name-'0');
}
inline U mode;
inline void Creation(U id,int army,bool flag) { std::printf(" +%u/%d/%u",id,army,unsigned(flag)); }
inline void Placement(char type,U id,int bone) { std::printf(" %c%u/%d",type,id,bone); }
inline bool Advance(U id) {
    std::printf(" >%u",id);
    return ((mode+id)%4)==0;
}
inline void Removed(U id) { std::printf(" -%u",id); }

template<class Driver> int Run(int n) {
    static constexpr U fidelities[]{0,1,2,3,31,32,33,34};
    for (int i=0;i<n;++i) {
        U trial=U(i);
        std::printf("%u",trial);
        {
            Driver d(fidelities[trial%8]);
            mode=trial/8;
            for (U k=0;k<15;++k) {
                char name[48];
                U bits=(trial/16+k*5)%8;
                std::snprintf(name,sizeof(name),k==4?"miss%u":(k%3?"%u":"%u-long-emitter-blueprint"),bits);
                auto* item=d.Add((k+trial)%5,int(k)-3,name,int(trial%7)-1,((trial+k)%2)!=0);
                Require(bool(item)==(k!=4));
                if (k==2 || k==8 || k==11) d.Expire(item);
                if (k==8) d.Expire(item);
                if (k==5 || k==12) {
                    if (trial%2) d.Collect();
                    d.Step();
                    ++mode;
                    if (trial%3) d.Collect();
                }
            }
            if (trial%5) d.Step();
            if (trial%7==0) d.Collect();
        }
        std::puts("");
    }
    return 0;
}
} // namespace emgr

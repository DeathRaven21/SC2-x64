#pragma once
#include "float_fixture.h"
#include <string>

namespace uimanager {
using U=unsigned;
inline void Check(bool value) { if (!value) std::abort(); }
struct Trial {
    U n,windows,start,at,count,alpha,x,y;
    std::string shader;
    explicit Trial(U index,floats::Random& r) : n(index),windows(index%11),start((index/11)%17),
        at(r.Next()%(start+1)),count(r.Next()%20) {
        auto value=[&](U k) {
            U bits[]{0u,0x80000000u,1u,0xff800000u,0x7f800000u,0x7fa12345u,0xffc32112u,0x3f800000u};
            return (n+k)%4 ? r.Next():bits[((n+k)/4)%8];
        };
        alpha=value(0);x=value(1);y=value(2);
        U length=n%80;
        for (U i=0;i<length;++i) shader.push_back(char('A'+r.Next()%26));
        if (length && n%9==0) shader[r.Next()%length]=0;
    }
    void Print(U state,const char* name,U a,U u,U v,U skip,U links) const {
        std::printf("%u %s %08x %08x %08x %u %u ",state,name,a,u,v,skip,links);
    }
    template<class H> void Test(H& h) const {
        h.Set(*this);
        h.Sample(*this);
        h.SetOther(1);
        h.Change(1);
        h.Sample(*this);
        h.Change(2);
        h.Sample(*this);
        h.Change(1);
        h.Sample(*this);
        h.Change(n%3);
        h.SetOther((n>>2)%3);
        h.Sample(*this);
        h.Windows(*this);
        h.Sample(*this);
        h.Insert(*this);
        h.Close(n%2);
        std::puts("");
    }
};
template<class Host> int Run(int argc,char** argv) {
    floats::Random r{0xa4c3a0u};
    U n=argc>1 ? std::atoi(argv[1]):2048;
    for (U i=0;i<n;++i) {
        Host host;
        Trial(i,r).Test(host);
    }
    return 0;
}
} // namespace uimanager
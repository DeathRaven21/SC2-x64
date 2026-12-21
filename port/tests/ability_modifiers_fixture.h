#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"
#include <cstring>

namespace modifiers {
using anires::Check;
using anires::U;
using floats::Bits;
inline void Show(U value) { std::printf("%x,",value); }
inline constexpr const char* ids[]={"alpha","beta","slot-not-equal-to-the-blueprint","delta","omega","two"};
inline constexpr const char* keys[]={"BETA","Alpha","SLOT-NOT-EQUAL-to-the-blueprint","absent","OMEGA","ALPHA"};
inline constexpr const char* resources[]={"ENERGY","Mass","research","ECON_MASS","ECON_RESEARCH","0","1",""};
struct Sample {
    U count,initial,enables,disables;
    bool require,record;
    float stored[3],given[3],sourceAmount,targetAmount;
    const char* source;
    const char* target;
    Sample(U i,floats::Random& r) {
        count=r.Next()%7;initial=r.Next();enables=r.Next()%7;disables=r.Next()%7;
        require=i&1;record=i&2;source=resources[(i/4)%8];target=resources[(i/32)%8];
        for (auto& v:stored) v=float(r.Next()%9)*.25f;
        for (auto& v:given) v=float(r.Next()%17)*.125f;
        sourceAmount=float(int(r.Next()%12)-2)*.25f;
        targetAmount=float(int(r.Next()%24)-4)*.125f;
        if (i%19==0) sourceAmount=floats::FromBits(0x7fc01234);
        if (i%23==0) targetAmount=-0.f;
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):2048;
    floats::Random r{0x6b1aa0};
    Driver::Init();
    {
        Driver d;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Sample s(i,r);
            d.Prepare(s);
            d.Capture();
            d.Change();
            d.Restore();
            d.Transfer(s);
            d.Release();
            std::puts("");
        }
    }
    Driver::Finish();
    return 0;
}
} // namespace modifiers

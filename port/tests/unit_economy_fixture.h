#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"

namespace unitecon {
using anires::Check;
using anires::U;
using floats::Bits;
using floats::FromBits;
inline void Show(U n) { std::printf("%x,",n); }

inline constexpr const char* script=R"lua(
result=''
actor={}
function actor:OnConsumptionActive() result=result..'C' end
function actor:OnConsumptionInActive() result=result..'c' end
function actor:OnProductionActive() result=result..'P' end
function actor:OnProductionInActive() result=result..'p' end
)lua";

struct Values {
    float rates[5],available[3],storage[2];
    bool live,built,natural,consume,produce;
    Values(U n,floats::Random& r) {
        live=n%7!=1;built=n%11!=2;natural=n&2;consume=n%9!=2;produce=n%5!=1;
        for (auto& x:rates) x=float(int(r.Next()%2048)-256)*.003f;
        for (auto& x:available) x=float(r.Next()%90)*.007f;
        for (auto& x:storage) x=n%3?float(int(r.Next()%4000)-50)*.125f:0;
        if (n%13==2) rates[n%2]=0;
        if (n%17==5) available[n%2]=FromBits(0x80000000);
        if (n%19==4) available[n%2]=FromBits(0x7fc07190);
        if (n%23==1) rates[n%5]=FromBits(0x7f800000);
        if (n%43==3) storage[n%2]=FromBits(0x7fc03456);
        if (n%47==5) rates[n%5]=FromBits(0x7f801234);
        if (n%53==6) storage[n%2]=FromBits(0x80000000);
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    floats::Random random{0x79df40};
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        Driver run;
        for (U j=0;j<6;++j) {
            Values v(i*6+j,random);
            run.Prepare(v);
            if (j) {
                run.Consumption(v.consume);
                run.Supply(v);
                if (j==2 || j==5) run.Consumption(v.consume);
            }
            run.Production(v.produce);
            if (j==1) run.Production(v.produce);
            run.Tick();
            run.Trace();
        }
        run.Release();
        std::putchar('\n');
    }
    return 0;
}
} // namespace unitecon

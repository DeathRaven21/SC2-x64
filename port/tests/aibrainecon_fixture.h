#pragma once
#include "float_fixture.h"
#include <string>

namespace aibrainecon {
using U=uint32_t;
using floats::Print;
using floats::Bits;
struct Value { float v[3]; };
static_assert(sizeof(Value)==12);
constexpr const char* setup=R"lua(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
function exercise(k,resource,x)
    given=0
    if k%5==0 then brain:GiveResource(resource,x)
    elseif k%5==1 then brain:GiveStorage(resource,x)
    elseif k%5==2 then given=brain:TakeResource(resource,x)
    elseif k%5==3 then brain:SetMaxStorage(resource,x)
    else brain:SetResourceSharing(({false,true,0,"false"})[k%4+1]) end
end
function query(resource)
    stored=brain:GetEconomyStored(resource)
    ratio=brain:GetEconomyStoredRatio(resource)
    income=brain:GetEconomyIncome(resource)
    usage=brain:GetEconomyUsage(resource)
    requested=brain:GetEconomyRequested(resource)
    trend=brain:GetEconomyTrend(resource)
    water=brain:GetMapWaterRatio()
end
)lua";
constexpr const char* fields[]{"given","stored","ratio","income","usage","requested","trend","water"};
constexpr const char* names[]{"ENERGY","MASS","RESEARCH","ECON_ENERGY","ECON_MASS","ECON_RESEARCH"};
constexpr const char* stats[]{"Economy_TotalConsumed_Mass","Economy_TotalConsumed_Energy",
                              "Units_MassValue_Built","Units_EnergyValue_Built"};
constexpr Value initial{{127.75f,254.5f,45.125f}};
constexpr int width=81,height=67;

template<class Driver> int Run(int argc,char** argv) {
    Driver driver;
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])) : 2048;
    floats::Random rng{0x6402d0};
    driver.Save();
    for (unsigned i=0;i<n;++i) {
        std::printf("%u ",i);
        float amount=(int(rng.Next()%8193)-4096)/8.f;
        if (i%13==0) amount=0;
        auto vec=[&] { return Value{{rng.Value(),rng.Value(),rng.Value()}}; };
        Value values[]{vec(),vec(),vec()};
        driver.Prepare(i,values);
        std::string r=names[i%6];
        driver.Execute("exercise("+std::to_string(i)+",'"+r+"',"+std::to_string(amount)+")",false);
        driver.Execute("query('"+r+"')",i%29==0);
        for (auto key:fields) Print(driver.Read(key));
        if (i%7==0) {
            Value value=vec();
            switch ((i/7)%7) {
                case 0: value.v[0]=0x1p63f; break;
                case 1: value.v[1]=-0x1p63f; break;
                case 2: value.v[2]=0x1.fffffep62f; break;
                case 3: value.v[1]=-0.875f; break;
                case 4: value.v[2]=floats::FromBits(0x7fc12345); break;
            }
            driver.Storage(value);
        }
        if (i%11==0) driver.Refund(vec(),i%2!=0);
        if (i%17==0) {
            auto v=vec();
            driver.Extra(i,v,rng.Next());
        }
        if (i%23==0) Print(driver.Take(vec()));
        driver.Save();
    }
    return 0;
}
} // namespace aibrainecon

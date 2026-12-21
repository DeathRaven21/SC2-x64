#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace rates {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"unitrates line %d\n",line);std::abort(); }
}
inline U Bits(float f) { U bits;std::memcpy(&bits,&f,4);return bits; }
inline void Print(U bits) { std::printf("%x,",bits); }

constexpr auto setup=R"lua(
actor={}
result=''
function actor:OnConsumptionActive() result=result..'+' end
function actor:OnConsumptionInActive() result=result..'-' end
function actor:OnProductionActive() result=result..'P' end
function actor:OnProductionInActive() result=result..'p' end
setmetatable(actor,{__index=unit_methods})
function rates(i,v,production,consumption,busy,blocked)
    result=''
    assert(actor:SetConsumptionActive(consumption)==consumption)
    assert(actor:SetProductionActive(production,'tail')=='tail')
    assert(actor:SetBusy(busy)==nil)
    assert(actor:SetBlockCommandQueue(blocked)==nil)
    actor:SetBuildRate(v)
    actor:SetBuildCostMultiplier('ENERGY',i*.125)
    actor:SetBuildCostMultiplier('ECON_MASS',v)
    actor:SetBuildCostMultiplier('RESEARCH',123)
    actor:SetBuildTimeMultiplier(v)
    actor:SetConsumptionPerSecondEnergy(i*.5)
    actor:SetConsumptionPerSecondMass(v)
    actor:SetProductionPerSecondEnergy(v)
    actor:SetProductionPerSecondMass(i*2)
    actor:SetProductionPerSecondResearch(v)
    actor:SetRepairRate(v)
    actor:SetRepairScanRadius(v)
    actor:SetMaxRepairDistance(v)
    actor:SetMaxCaptureDistance(v)
end
function trace()
    local function mark(v) result=result..'/'..v end
    mark(actor:GetBuildRate())
    mark(actor:GetBuildTimeMultiplier())
    mark(actor:GetConsumptionPerSecondEnergy())
    mark(actor:GetConsumptionPerSecondMass())
    mark(actor:GetProductionPerSecondEnergy())
    mark(actor:GetProductionPerSecondMass())
    mark(actor:GetProductionPerSecondResearch())
    mark(actor:GetResourceConsumed())
    actor:RevertRepairRate()
    actor:RevertRepairScanRadius()
    actor:RevertMaxRepairDistance()
    actor:RevertMaxCaptureDistance()
end
)lua";

struct Sample {
    float defaults[4];
    U flags[2];
    float amount;
    std::string command;
    explicit Sample(U i) {
        U seed=i*0x9e3779b1u+0x35a1357;
        auto next=[&]() { seed=seed*1664525u+1013904223u;return seed; };
        for (float& v:defaults) v=float(int(next()%4097)-800)*.0625f;
        flags[0]=next();flags[1]=next();
        amount=float(next()%57)*.125f;
        const char* values[]={"nil","true","{}","'2.125'","-4.5","0","-0","7.125","false","'not a number'"};
        const char* bools[]={"false","true","0","nil","{}","'no'"};
        command="rates("+std::to_string(i)+","+values[i%10];
        for (U j=0;j<4;++j) command+=","+std::string(bools[(next()>>9)%6]);
        command+=")";
    }
};

template<class Driver> int Cases(int argc,char** argv) {
    Driver run;
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        run.Step(Sample(i));
    }
    return 0;
}
} // namespace rates

#pragma once
#include "buildprogress_fixture.h"

namespace transfer {
using namespace buildprogress;
inline constexpr char callbacks[]=R"(
receiver={
 OnUnitCapLimitReached=function() result=result.."U" end,
 OnFailedUnitTransfer=function() result=result.."F" end
}
actor.OnHealthChanged=function(self,x,y) result=result.."H"..x.."/"..y end
actor.OnAwardExperience=function(self,amount,total) result=result.."A"..amount.."/"..total end
)";
inline const char* const names[]={"Units_MassValue_Lost","Units_EnergyValue_Lost",
                                "Enemies_MassValue_Destroyed","Enemies_EnergyValue_Destroyed",
                                "Experience_Earned"};
struct Trial : Sample {
    explicit Trial(U i):Sample(i) { related=false;building=false;repair=true; }
    bool Null() const { return n%29==0; }
    bool Dead() const { return n%23==1; }
    bool Destroyed() const { return n%19==2; }
    bool Ignore() const { return n%5==1; }
    float Cap() const { return float(n%4); }
    float Cost() const { return float(1+n%3)*.75f; }
    float Mass() const { return float(n%13)*2.25f; }
    float Energy() const { return float(n%19)*1.75f; }
    U Experience() const { return n%19==6?0x80000011:5*n+3; }
    float HP() const { return float(n%23)*5.f; }
    const char* Name() const {
        return n%3==0?"":n%3==1?"Lead squad":"A particularly long original unit name";
    }
    unsigned Layer() const { return n%6?1u<<(n%5):0; }
    bool Succeeds() const { return !Null() && !Dead() && !Destroyed() && (Ignore() || Cap()>=Cost()); }
};
template<class D> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        Trial q(i);
        std::printf("%u ",i);
        D d(q);
        d.Transfer(q);
        d.Trace();
    }
    return 0;
}
} // namespace transfer

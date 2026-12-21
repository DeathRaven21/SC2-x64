#pragma once
#include "buildcheck_fixture.h"
#include <string>
#include <memory>

namespace mobileprops {
using namespace placement;
constexpr U count=12;
constexpr Vector3 site{8,20,8};
inline std::string Script(U n) {
    std::string text="result='' __blueprints={[13]={}} builder={} ";
    std::string reward[]={"return 0.75","return '0.875'","return nil","return 0.9,0.1","return","return false","return -2","return 0.625"};
    if (n%9) text+="function builder:GetRebuildBonus(bp) if self==builder and bp==__blueprints[13] then result=result..'R' end "+
        reward[n%8]+" end ";
    for (U j=0;j<count;++j) {
        std::string name="p"+std::to_string(j);
        U f=n+j*3;
        const char* assoc[]={"'ReBuILD'","'old'","45","'rebuild'","false","'REBUILD'"};
        text+=name+"={AssociatedBP="+assoc[f%6]+"} ";
        if (j==2) continue;
        text+="function "+name+":OnKilled(unit,reason,overkill) if self=="+name+" then result=result..'"+
              std::to_string(j)+"' end if unit==builder then result=result..'u' end "
              "if reason=='direct' then result=result..'d' elseif reason=='' then result=result..'e' end "
              "if overkill=="+std::to_string(n%10)+" then result=result..'o' end end ";
    }
    return text;
}
inline Vector3 Position(U n,U j) {
    constexpr float dx[]{0,.0005f,.001f,-.002f,1,2,3};
    float x=j<3 ? 0:dx[(n*3+j)%7];
    float y=j<6 ? float(j):n%3 ? 10.f:1050.f;
    return {site.x+x,site.y+y,site.z};
}
inline U Ordinal(U n,U j) { return j<3 ? 0:(n+j)%4; }
inline float Fraction(U n,U j) { return float((n*7+j+1)%16)*.0625f; }
template<class Driver> int Run(U limit) {
    for (U n=0;n<limit;++n) {
        std::printf("%u ",n);
        auto d=std::make_unique<Driver>();
        d->Run(n);
    }
    return 0;
}
} // namespace mobileprops

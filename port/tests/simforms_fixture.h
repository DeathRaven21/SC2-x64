#pragma once
#include "float_fixture.h"
#include <string>

namespace simforms {
using U=unsigned;
inline void Show(U x) { std::printf(" %08x",x); }
struct Case {
    U n;
    U Bits(U j) const {
        if (!(n%7)) {
            const U values[]{0,0x80000000,0x7fa01234,0xff800000,0x3f800000};
            return values[(n+j)%5];
        }
        return 0x251731u+0x9e3779b9u*(n+7*j);
    }
    std::string Script() const {
        const char* expr[]={"COMMON","missing","EVEN -MOBILE","AIR, LONG_CATEGORY_NAME","item3",
                           "MOBILE -ODD","ODD LONG_CATEGORY_NAME","AIR -EVEN, item0","EVEN AIR"};
        return "actor={} result='' local x=ParseEntityCategory('"+std::string(expr[n%9])+
            "') local y=ParseEntityCategory('"+std::string(expr[(n/9)%9])+R"lua(')
            for _,item in ipairs({x,y,x+y,x-y,x*y,y-x}) do
                result=result..(EntityCategoryEmpty(item) and '0' or '1')
            end
        )lua";
    }
    std::string Shake() const {
        return "local i="+std::to_string(n)+R"lua(
            local function hit(...) assert(select('#',methods.ShakeCamera(actor,...))==0) end
            for j=0,i%6 do hit(i*.25,j*-.5,'3.25',.125) end
            if i%2==0 then hit('8.5',nil,false,{}) else hit() end
        )lua";
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Case q{i};
        Driver d;
        std::printf("%u ",i);
        for (U j=0;j<(i*11)%80;++j)
            d.f.Add("item"+std::to_string(j),{"COMMON",j%2?"EVEN":"ODD",
                    j%3?"SHORT":"LONG_CATEGORY_NAME"},j%5?"AIR":"MOBILE");
        d.Play(q);
        std::putchar('\n');
    }
    return 0;
}
} // namespace simforms

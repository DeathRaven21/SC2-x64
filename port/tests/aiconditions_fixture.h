#pragma once
#include "skirmres_fixture.h"

namespace aiconditions {
using skirmres::U;
using skirmres::Value;
constexpr U Count=177;
constexpr const char* script=R"lua(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
setmetatable(other,{__index=moho.aibrain_methods})
function start(b)
    assert(select('#',b:StartSkirmishConditions('unused'))==0)
end
)lua";
struct Trial {
    U i;
    U Size() const {
        const U sizes[]{0,1,2,49,50,51,99,100,101,125,177};
        return sizes[i%11];
    }
    U Period() const {
        const U periods[]{50,50,50,11,99,250};
        return periods[(i/11)%6];
    }
    U Type(U j) const { return (j*5+i)%11==1 ? 48:(j+i)%9==2 ? 49:(j+i)%27; }
    U First() const { return i%5==0 ? 0:i%5==1 ? Size():i%5==2 ? 999:i%5==3 ? Size()-1:i%7; }
    bool Second() const { return i%3==0; }
    U QueryCount() const { return i%4+1; }
    U Armies() const { return i%5; }
    bool Probe(U j,bool second,U k) const {
        Value(j+256*second);
        return (i+k+j)%2;
    }
};
template<class Pair>
int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):144;
    for (U i=0;i<n;++i) {
        Trial t{i};
        Pair f(t);
        for (U j=0;j<12;++j) f.Step(j);
        f.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace aiconditions

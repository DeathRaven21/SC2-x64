#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <initializer_list>
#include <string>

namespace unitrestrict {
using U=std::uint32_t;
constexpr const char* init=R"(
brain,other,actor={},{},{}
function step(i)
    local m,u=unit_methods,actor
    local function none(...) assert(select('#',...)==0) end
    if i==0 then none(m.AddBuildRestriction(u,alpha))
    elseif i==1 then none(m.AddBuildRestriction(u,beta))
    elseif i==2 then none(m.AddBuildRestriction(u,alpha))
    elseif i==3 then none(m.RemoveBuildRestriction(u,alpha))
    elseif i==4 then none(m.RemoveBuildRestriction(u,beta))
    elseif i==5 then none(m.AddBuildRestriction(u,beta))
    else none(m.RestoreBuildRestrictions(u)) end
end
)";
inline void Record(bool dirty,bool helper,U first,const U* begin,const U* end) {
    std::printf(" %d%d/%u/%u",dirty,helper,first,U(end-begin));
    for (;begin!=end;++begin) std::printf(":%x",*begin);
}
template<class Host> int Cases(int argc,char** argv) {
    Host host;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        U j=(i*31)%543,k=i*13%335;
        host.Put("alpha",{j,j+i%9,k});
        if (i%6==1) host.Put("beta",{});
        else host.Put("beta",{j,k+3,i%4?i%55:1024+i%2048});
        for (unsigned n=0;n<8;++n) host.Step("step("+std::to_string(n)+")");
        std::putchar('\n');
    }
    return 0;
}
} // namespace unitrestrict

#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace uioverlay {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr U ids[]{0,15,40,100,101,0x7fffffffu,0x80000000u,0xffffffffu};
constexpr const char* names[]{"zero","small","forty",nullptr,nullptr,"maximum","minimum","negative"};
constexpr const char setup[]=R"(
zero={} small={} forty={} maximum={} minimum={} negative={}
local values={false,true,0,1,'false',{},nil}
function test(i)
    local function n(...) return select('#',...) end
    local a,b=values[i%7+1],values[math.floor(i/7)%7+1]
    argument=values[math.floor(i/3)%7+1]
    local s=n(RenderOverlayMilitary(a))..n(RenderOverlayIntel(b))
    s=s..n(RenderOverlayEconomy(a))..n(TeamColorMode(b))
    s=s..tostring(IsRetailBuild())..n(IsRetailBuild(false))
    for _,id in ipairs({0,15,40,100,101,-1,123,'-2147483648','2147483647','-1  ','-001trailing',
                        '40.25','  +15','0x10','','invalid','10100000','99999999999','-2147483649','15\000ignored'}) do
        local u=GetUnitById(id)
        local found=u==zero and 'z' or u==small and 's' or u==forty and 'f' or u==maximum and 'a'
                or u==minimum and 'b' or u==negative and '-' or u==nil and '.' or '?'
        s=s..n(GetUnitById(id))..found
    end
    result=s
end
)";
template<class T> int Run(int argc,char** argv) {
    T d;
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) d.Test(i,i%5!=2);
    return 0;
}
} // namespace uioverlay

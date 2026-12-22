#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace armyrelation {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline constexpr const char* names[]{"RED","red","2","Blue army with a long name"};
constexpr const char* probe=R"lua(
local values={1,2,3,4,1.75,'2','Red','blue army WITH A long name'}
local r={}
local function record(...)
    local n=select('#',...)
    local v=...
    r[#r+1]=n==0 and '-' or n==1 and (v and '1' or '0') or '?'
end
for i,a in ipairs(values) do
    for j,b in ipairs(values) do
        record(IsAlly(a,b))
        record(IsEnemy(a,b))
        record(IsNeutral(a,b))
    end
end
result=table.concat(r)
)lua";
struct Trial {
    U index;
    bool Active() const { return index%29!=0; }
    U Id(U a) const { return a==3 && (index&8) ? ~0u : (a+index)%4; }
    U Mask(U a,U k) const { return (0xb45f2397u*(index+12*a)+k*0x432a8f49u)>>(4*a); }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver ui;
    for (auto key:{"nil","false","{}","-1","0","5","1.75","'red'","'2'","'Blue army with a LONG name'","'unknown'"})
        ui.Lookup(std::string("sample=")+key);
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    for (U i=0;i<n;++i) ui.Test({i});
    return 0;
}
} // namespace armyrelation

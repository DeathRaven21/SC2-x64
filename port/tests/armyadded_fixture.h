#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
namespace armyadded {
using U=std::uint32_t;
constexpr U count=12;
inline void Check(bool ok,int line=__builtin_LINE()) { if (!ok) { std::fprintf(stderr,"check %d\n",line);std::abort(); } }
inline std::string Name(U i) { return "unit"+std::to_string(i); }
inline U Id(U i) { return 0xe0000000u+(11*i)%count; }
inline constexpr char script[]=R"(
result=""
brain={UnitAddedToArmy=function(self,unit)
   if self==brain then result=result..unit.name end
end}
for i=0,11 do _G["unit"..i]={name=string.char(65+i)} end
)";
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Driver d(i);
        for (U k=0;k<count;++k) d.Change((i+5*k)%count,true);
        d.Trace();
        for (U k=0;k<count;++k) d.Change((i+7*k)%count,(i>>k)&1);
        d.Trace();
        for (U k=0;k<count;++k) d.Change(k,false);
        d.Trace();
        d.End();
    }
    return 0;
}
} // namespace armyadded

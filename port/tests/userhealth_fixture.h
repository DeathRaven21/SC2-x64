#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace userhealth {
using U=std::uint32_t;
#define HealthCheck(condition) do { if (!(condition)) { std::fprintf(stderr,"userhealth line %d\n",__LINE__);std::abort(); } } while (false)

inline constexpr char script[]=R"(
first={id='f'}
second={id='s'}
result=''
function import(path)
    result=result..(path=='/lua/ui/game/gamemain.lua' and 'i' or '?')
    return {OnFocusArmyUnitDamaged=function(v)
        result=result..((v==first or v==second) and v.id or '?')
        return 123,'unused'
    end}
end
)";
inline constexpr const char* names[]={"first","second"};
inline constexpr const char* logListener[]={
    "result=result..'A'","result=result..'B'","result=result..'C'","result=result..'D'"
};
template<class Session> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    Session ui;
    for (int i=0;i<n;++i) {
        ui.Start(i&15);
        for (unsigned step=0;step<5;++step) {
            U unit=(i+step)&1;
            bool loss=((i>>4)^step)&1;
            ui.Emit(unit,loss,step?0u:U((i>>5)%4));
        }
        std::puts(ui.Result().c_str());
    }
    return 0;
}
} // namespace userhealth

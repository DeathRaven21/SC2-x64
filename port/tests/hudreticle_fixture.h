#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace hudreticle {
using U=std::uint32_t;
inline constexpr const char* source=R"(
orders={
    RULEUCC_Invalid={reticle='Invalid'},
    RULEUCC_Attack={reticle='Attack'},
    RULEUCC_Move={reticle='Move'},
    RULEUCC_Stop={reticle=''},
    RULEUCC_Guard={reticle='GuardAgainstAttack'},
    RULEUCC_RetaliateToggle={},
    RULEUCC_Jump={reticle=42},
    RULEUCC_Ability=setmetatable({},{__index={reticle='Inherited'}})
}
setmetatable(orders,{__index=function(t,key)
    if key=='RULEUCC_Patrol' then return {reticle='Inherited'} end
end})
)";
template<class F> int Run(int argc,char** argv,F test) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):4096;
    for (unsigned i=0;i<n;++i) {
        U mask=i<32?1u<<i:i<64?0:i<2048?i:(i*1664525u+1013904223u);
        std::printf("%u/%08x ",i,mask);
        for (auto* name:{"Invalid","Attack","Move","attack","GuardAgainstAttack",
                         "Inherited","Patrol","","42"}) std::putchar(test(mask,name)?'1':'0');
        std::putchar('\n');
    }
    return 0;
}
} // namespace hudreticle

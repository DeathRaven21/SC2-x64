#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
namespace unitarmor {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Emit(const char* name,U bits) { std::printf("[%s]=%08x",name,bits); }
inline constexpr char script[]=R"(
actor={}
function import(path)
    assert(path=='/lua/common/armordefinition.lua')
    return {armordefinition={
        {'Light','Normal 0.9','  Heavy   1.25','Heavy -1.5','laser .6damage','Laser -.015e+2'},
        {'LIGHT','bad 1'},
        {'Heavy','Heavy 0.333333333','Normal\t.5','Laser +3','-1 -0','-2 +0.0'},
        {'Empty','',' ','   ','\000hidden'},
        {'Another long class of armor','verylongdamagetype00000 .013','Short','Empty ','Nope abc'},
        {'Custom','Custom '..number,'Normal '..number,'\tA \t2',' C  3.14592E-4','a 1.0e'},
    }}
end
)";
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    const char* names[]={"light","HEAVY","Empty","Another long class of armor","missing","CUStom"};
    for (U i=0;i<count;++i) {
        Driver d;
        auto number="number='"+std::to_string(int(i)-173)+".000934e-2junk'";
        d.Run(number.c_str());
        d.Apply(names[i%6]);
        d.Apply(names[(i/6)%6]);
        d.Apply(names[5]);
        std::puts("");
    }
    return 0;
}
} // namespace unitarmor

#pragma once
#include "float_fixture.h"
#include <string>

namespace simchunk {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"simchunk line %d\n",line);
        std::abort();
    }
}
inline constexpr const char* init=R"(
unit={code='u'}
function save()
    local u=SelectedUnit()
    result=result..(u and u.code or '-')
end
)";
inline constexpr const char* start=R"(
__selected_unit='earlier'
result=tostring(SelectedUnit())
assert(select('#',SelectedUnit())==1)
assert(select('#',SimConExecute('Probe89 a b'))==0)
tick=GetGameTick()
elapsed=GetSystemTimeSecondsOnlyForProfileUse()
)";
inline constexpr const char* finish=R"(
result=result..':'..tostring(SelectedUnit())..':'..tostring(__selected_unit)
)";
inline constexpr const char* players[]={"A","The longer player name","C"};
inline constexpr const char* forms[]={
    "SelectedUnit","SimConExecute","GetGameTick","GetSystemTimeSecondsOnlyForProfileUse"
};
inline void Show(U value) { std::printf("%x ",value); }
inline void Message(const char* line) { std::printf("[%s]",line); }
struct Trial {
    U i;
    U Sender() const { return i%5==2 ? 0xff:i%3; }
    U Tick() const { return i==2 ? ~0u:i*2654435761u; }
    std::int64_t Clock() const { return (std::int64_t(1)<<60)+std::int64_t(i)*10000019; }
    bool Cheats() const { return i%2; }
    bool Selected() const { return i&2; }
    const char* Command() const {
        static const char* tests[]={
            "SimLua", "SimLua save()", "SimLua save() __selected_unit='changed'",
            "SimLua result = result .. 'x' save()", "SimLua save() return 1,2,3",
            "SimLua result = result .. '100%' save()", "SimLua local x =",
            "SimLua save() error('fixture')", "SimLua save(); SimLua save()",
            "SimLua SimConExecute('Probe89') save()",
        };
        return tests[(i/4)%10];
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1 ? std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        d.Run(Trial{i});
        std::puts("");
    }
    return 0;
}
} // namespace simchunk

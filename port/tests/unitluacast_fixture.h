#pragma once
#include "float_fixture.h"
#include <string>

namespace unitluacast {
using U=std::uint32_t;
inline constexpr auto init=R"(
actor,other,entity,expired,empty={},{},{},{},{}
number,yes,no,text=42,true,false,'sample'
)";
inline constexpr auto refs=R"(
holder=actor._c_object
alias={_c_object=other._c_object}
old=expired._c_object
)";
inline constexpr const char* keys[]={"actor","other","entity","expired","empty","holder",
    "alias","old","nil","yes","no","number","text"};
struct Trial {
    const char* key;
    U move,command,type,mode,previous;
    std::string token;
    explicit Trial(U i):key(keys[i%(sizeof keys/sizeof *keys)]),move(i%12),command(i%46),
        type(i%4),mode(i%3),previous(i*0x61c88647u) {
        token=i%3==0 ? "":i%3==1 ? "test_value":"lua_stat_string_"+std::to_string(i);
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) d.Play(Trial(i));
    return 0;
}
} // namespace unitluacast

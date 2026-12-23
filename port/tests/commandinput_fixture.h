#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace commandinput {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* script=R"lua(
orders={
    RULEUCC_Move={bitmapId="move"},
    RULEUCC_Attack={bitmapId="attack_long_identifier"},
    RULEUCC_Guard={},
    RULEUCC_Nuke={bitmapId=""},
    RULEUCC_Invalid={bitmapId="invalid"}
}
)lua";
struct Trial {
    U i;
    U Type() const { constexpr U types[]={13,16,14,15,12,17,1,13,16};return types[i/17%9]; }
    U Button() const { return i%17; }
    U Cap(int k) const { return 0xa00+((i*349u+k)&0xfffu); }
    std::string Id(int k) const {
        return (i+k)%5?"button_"+std::to_string(k)+"_long_ability_identifier":std::string();
    }
    std::string UnitOrder() const {
        constexpr const char* names[]={"","Ab","MiXeD\\slash/long/ability","123456789ABCDEF","123456789ABCDEFG"};
        return names[(i/7)%5];
    }
    U Command() const {
        constexpr U caps[]={1,4,0x10,0x400,0x80000000,0x40,5,0x80000004,1,4};
        return caps[(i/3)%10];
    }
    static void Report(char kind,U cap,const char* id) { std::printf(" %c%x/%s",kind,cap,id); }
};
template<class Runner> int Run(int argc,char** argv) {
    Runner player;
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        auto file=player.Test({i});
        std::printf(" [%s]\n",file.c_str());
    }
    return 0;
}
} // namespace commandinput

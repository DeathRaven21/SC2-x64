#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace uifocus {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline float Number(U n) { float f;std::memcpy(&f,&n,4);return f; }
inline std::string logged;
struct Trial {
    U i;
    int Focus() const { return int(i%6)-2; }
    bool Allow() const { return i/7%2; }
    bool Debug() const { return i/11%3==0; }
    U Client() const { return i/17%5==2?255:0; }
    float Position(U k) const {
        constexpr U values[]={0x7fa12345,0xff800000,0x7f800000,0x80000000,1,0x807fffff};
        return i%5?float(int(i)-17)*float(k+1)*.03125f:Number(values[(i+k)%6]);
    }
    std::string Script() const {
        const char* args[]={"-1","1","2","'3'","0","-2","2.8","5","nil","true","","'none'","0/0","1/0"};
        return std::string(R"(
local p=GetMouseScreenPos()
x,y=p.x,p.y
result=#p..':'..tostring(p.z)..':'..GetFocusArmy()..':'..tostring(IsObserver())
result=result..':'..select('#',SetFocusArmy()")+args[i%14]+"))";
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        logged.clear();
        auto result=d.Run({i});
        std::printf("%u %08x %08x %s %d [%s]\n",i,d.Read("x"),d.Read("y"),
                    result.c_str(),d.Focus(),logged.c_str());
    }
    return 0;
}
} // namespace uifocus

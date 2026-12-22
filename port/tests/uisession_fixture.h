#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace uisession {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr U ids[]={0,5,0xffffffffu,0x80000000u};
struct Trial {
    U i;
    int Speed() const { return int(i%27)-11; }
    int Limit() const { return int(i/7%21)-10; }
    int Focus() const { return int(i/3%8)-2; }
    U Slots() const { return i%7; }
    bool Live(U k) const { return (i>>k)%4!=0; }
    U Mix(U k) const { return (i*0x8c211fed+k*0xa7123db1)^0x5eba71f1; }
    const char* Name(U k) const {
        const char* values[]={"","ARMY_3","Nickname 1","a longer local army name","civilian"};
        return values[(i+k)%5];
    }
    const char* Personality(U k) const {
        const char* values[]={"human","Human","HUMAN","AI","human ","","a longer personality"};
        return values[(i*3+k)%7];
    }
    U Mask(U k,U n) const {
        U values[]={0,1,0x80000000u,0x80000001u,1u<<(Mix(k+n)%32),0x10081021};
        return values[(i+3*k+n)%6];
    }
    std::string Script() const {
        const char* args[]={"5","-1","2147483648","0","9","5.75","'5'","nil","false","{}","",
                            "1/0","0/0","-1.999","-2147483648","1e35","4294967296","-4294967296"};
        return std::string(R"(
local function dump(t)
    if type(t)~='table' then return tostring(t) end
    local s='{'..#t
    for k,v in pairs(t) do s=s..','..k..'='..dump(v) end
    return s..'}'
end
result=GetSimRate()..':'..dump(GetArmiesTable())..':'..select('#',GetArmyScore(3))
result=result..':'..select('#',DeleteCommand()")+args[i%18]+"))";
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        auto result=d.Run({i});
        std::printf(" %s\n",result.c_str());
    }
    return 0;
}
} // namespace uisession
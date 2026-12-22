#pragma once
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

namespace uieconomy {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float value) { U b;std::memcpy(&b,&value,4);return b; }
inline float Number(U bits) { float f;std::memcpy(&f,&bits,4);return f; }
constexpr const char script[]=R"(
local t=GetEconomyTotals()
local sharing=GetResourceSharing()
result=select('#',GetEconomyTotals())..'/'..select('#',GetResourceSharing())..':'..tostring(sharing)
       ..':'..GetSimTicksPerSecond()
local n=0
if t then
    for k,row in pairs(t) do
        result=result..' '..k
        for name,value in pairs(row) do
            n=n+1
            result=result..':'..name
            _G['value'..n]=value
        end
    end
    assert(n==18)
end
)";
struct Trial {
    U i;
    bool Session() const { return i%13!=0; }
    U Focus() const { return U(int(i%6)-2); }
    bool Sharing(U army) const { return (army+i/6)%2; }
    U Word(U army,U index) const {
        U seed=i*0x9e3779b9u+index*0x72d84765u+army*0x6849585bu;
        if (index<6) {
            constexpr U limits[]={0,1,0x01000001,0x7fffffff,0x80000000,0xffffffff};
            return i%4?seed:limits[(i/4+army+index)%6];
        }
        constexpr U values[]={0,0x80000000,0x7f800000,0xff800000,0x7fa12345,0xffd12345,0x1,0x807fffff};
        return i%7?seed:values[(index+i/7+army)%8];
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u %s",i,d.Run(t).c_str());
        if (t.Session()) for (U k=1;k<=18;++k)
            std::printf(" %08x",d.Read(("value"+std::to_string(k)).c_str()));
        std::puts("");
    }
    return 0;
}
} // namespace uieconomy

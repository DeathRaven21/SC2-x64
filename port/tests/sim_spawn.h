#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
namespace spawntest {
using U=std::uint32_t;
inline U Bits(float f) { U u; std::memcpy(&u,&f,4); return u; }
constexpr U count=7,armyIndex=3;
inline U Id(U j) { return ((j==0 ? armyIndex-1:j+1==count ? armyIndex+1:armyIndex)<<20)+j*173+3; }
inline float Cost(U i,U j) {
    if (i%8==0) return j==count ? 0x1p-23f:1.f;
    return float((i*61+17*j+j*i)%49)*.125f;
}
inline bool Skip(U i,U j) { return (i%8)!=0 && ((i*31u+j*i*17u+3u*j*j)&16); }
struct Input {
    float cap;
    bool ignore,notify;
    float pose[7];
    int mode;
    bool builder,flag,data;
    explicit Input(U i)
        : cap(i%8==0 ? 5.f:float((i*7)%133)*.125f),
          ignore((i&6)==6),notify(i&4),
          pose{1.f,float(i)*.125f,-3,2,-1,float(i)-16.f,3.25f},
          mode(int(i%5)-1),builder(i&2),flag(i&8),data(i&1) {}
};
constexpr const char* init=R"lua(
other={}
brain={calls=0}
function brain:OnUnitCapLimitReached() self.calls=self.calls+1 end
data={x=44}
function inspect(value)
    assert(value==nil or value==data)
    result=tostring(brain.calls)
end
)lua";
inline void Show(U i,float cap,bool ignore,float used,const float* pose,bool a,bool b,int mode,
                 bool builder,bool flag,bool data,U calls,bool alive,const std::string& result) {
    std::printf("%u %08x %d %08x ",i,Bits(cap),ignore,Bits(used));
    for (int j=0;j<7;++j) std::printf("%08x ",Bits(pose[j]));
    std::printf("%d%d %d %d%d%d %u %d %s\n",a,b,mode,builder,flag,data,calls,alive,result.c_str());
}
template<class Driver> int RunCases(int argc,char** argv) {
    Driver test;
    for (U i=0,n=argc>1 ? U(std::atoi(argv[1])):512;i<n;++i) test.Step(i,Input(i));
    return 0;
}
} // namespace spawntest

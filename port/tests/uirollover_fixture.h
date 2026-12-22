#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace uirollover {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline float Number(U n) { float f;std::memcpy(&f,&n,4);return f; }
constexpr U buildId=0x00100021,guardId=0x00200022,propId=0x20000023,missing=0xf0000000;
constexpr const char* objectNames[]={"primary","builder","guard"};
constexpr const char* bpNames[]={"ubp","second_blueprint_long","guardbp","propbp"};
constexpr const char setup[]=R"(
primary={id='a'} builder={id='b'} guard={id='c'}
function dump(t)
    if type(t)~='table' then return tostring(t) end
    local text='{'
    for k,v in pairs(t) do
        text=text..k..':'..(k=='userUnit' and v.id or dump(v))..','
    end
    return text..'}'
end
)";
constexpr const char script[]=R"(
local function call(...)
    result=select('#',...)..' '..dump(...)
end
call(GetRolloverInfo())
)";
struct Trial {
    U i;
    U Mode() const { return i%13; }
    bool Valid() const { return Mode()!=0; }
    U Target() const { return Mode()==1?3:Mode()==2?4:0; }
    U TargetId(U field) const {
        U mode=Mode();
        if (field==2) return mode==3 || mode==4?buildId:mode==5?propId:missing;
        if (field==0) return mode<7?buildId:mode<9?propId:missing;
        return mode<11?guardId:mode==11?propId:missing;
    }
    U Id(U k) const {
        return k==0?(i%5==0?0x30000020u:0x20u):k==1?buildId:guardId;
    }
    bool HasBP(U k) const {
        if (k==3) return i%3!=0;
        return k!=1 || Mode()>4 || i%5!=2;
    }
    U Flags(U k) const { return ((i/13+k+i/3)%4)*8; }
    U Motion(U k) const { return (i/4+k)%2; }
    U Color(U k) const { return (i+31*k)*0x01020305u; }
    bool Upgrade() const { return i%2; }
    int Count(U k,U n) const { return int(i*31+k*11+n*7)-500; }
    float Value(U k,U n) const {
        if (n==4) {
            constexpr U values[]={0,0x358637bc,0x358637bd,0xb58637bd,0x3fc00000,0x44800000,0xc0000000,1};
            return Number(values[(i/2+k)%8]);
        }
        if (n>=6 && i%17==0) return Number((i+n)%2?0x7f800000:0x7fa98765);
        return float(Count(k,n))*.03125f;
    }
    const char* Name(U k) const {
        const char* names[]={"","named","a considerably longer custom unit name"};
        return names[(k+i)%3];
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i)
        std::printf("%u %s\n",i,d.Run({i}).c_str());
    return 0;
}
} // namespace uirollover

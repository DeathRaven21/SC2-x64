#pragma once
#include "customaiowners_fixture.h"

namespace customaipreset {
using namespace customaiowners;
inline constexpr char setup[]=R"(
calls=0
function import(name)
    if name=="/lua/ui/lobby/aitypes.lua" then calls=calls+1 end
    return {}
end
)";
struct Case {
    U i;
    int Difficulty() const { return 1+int(i%4); }
    bool Enabled(U n) const { return (i&(4u<<n))!=0; }
    bool Have() const { return i%5!=1; }
    float Low() const { return i%7==1?.75f:-.25f; }
    float High() const { return i%7==2?Low():i%7==4?-.875f:1.5f; }
    float Range() const { return i%3?float(int(i%128)-20)*.015625f:Low(); }
    float Numeric() const { return i%9==2?floats::FromBits(0x7fa00001):float(i)*.125f; }
    int Index() const { return 1+int((i/3)%9); }
    std::string String() const { return Item(i+4); }
};
inline void Dump(int level,float current,float fill,const std::string& selected,float number,
                 const std::string& str,const std::string& a,const std::string& b,
                 const std::string& c,const std::string& d) {
    std::printf(" level%d",level);
    Word(floats::Bits(current));Word(floats::Bits(fill));Text(selected);
    Word(floats::Bits(number));Text(str);Text(a);Text(b);Text(c);Text(d);
    std::puts("");
}
template<class Probe> int Run(int argc,char** argv) {
    const U trials=argc>1?U(std::atoi(argv[1])):512;
    Probe p;
    for (U i=0;i<trials;++i) {
        std::printf("%u",i);
        p.Test(Case{i});
    }
    return 0;
}
} // namespace customaipreset
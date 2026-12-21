#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"
#include <array>

namespace unitinitial {
using anires::U;
using anires::Check;
using floats::Bits;
inline void Out(U value) { std::printf("%x ",value); }
inline void Emit(const std::string& name) {
    std::printf("%u:",U(name.size()));
    for (char c:name) std::printf("%02x",static_cast<unsigned char>(c));
    std::putchar(' ');
}
struct Sample {
    U n;
    U Intel(U j) const {
        U values[]{0,1,122,0x7fffffffu,0x80000000u,0xffffffffu,21,0};
        return (n&0x40)?values[(n+j)%8]:(n^j)*17;
    }
    float F(U j) const {
        switch ((n+j)%37) {
        case 0: return -0.f;
        case 1: return floats::FromBits(0x7f810003u+j);
        case 2: return floats::FromBits(0xffc00101u+j);
        case 3: return floats::FromBits(0x7f800000u);
        default: return (float(n%19)*13.125f-7.25f)*float(j+1);
        }
    }
    U Gain() const {
        constexpr U values[]{0,1,0x7fffffff,0x80000000u,0xffffffffu,16777217u,757,29};
        return values[n%8];
    }
    U Fire() const { return n%3; }
    U Command() const { return n*0xdef307u; }
    U Toggle() const { return n*0x13u; }
    U Ordinal() const { return n%77+170; }
    U BuilderId() const { return 0x400000u+n; }
    bool HasBuilder() const { return n&1; }
    bool Complete() const { return n&2; }
    bool Excluded() const { return n&4; }
    U Count() const { return n%11; }
    std::string Id(U i) const { return "skill/"+std::to_string(i); }
    std::string Requested(U i) const { return "SKILL\\"+std::to_string((i+n)%8); }
    std::string Slot(U i) const {
        switch ((i+n)%5) {
        case 0: case 1:return {};
        case 2:return std::string("slot\0x",6);
        case 3:return std::string(16,'x');
        default:return "dup";
        }
    }
    bool Enabled(U i) const { return (i^n)&1; }
    U Lookup(const std::string& id) const {
        Emit(id);
        for (U i=0;i<6;++i) if (id==Id(i)) return i;
        return 6;
    }
    U Groups() const { return n%6; }
    U Members(U i) const { return (n/6+i)%4; }
    std::string Name(U group,U item) const {
        return (n+item)%4 ? "entry-"+std::to_string(group)+"-"+std::to_string(item) : std::string(19,'R');
    }
};
template<class Run> int Cases(int argc,char** argv,Run run) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        run(Sample{i});
        std::puts("");
    }
    return 0;
}
} // namespace unitinitial

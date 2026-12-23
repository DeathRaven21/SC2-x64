#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace strategicmarkers {
using U=std::uint32_t;
using Geometry=std::array<U,7>;
inline void Check(bool pass) { if (!pass) std::abort(); }
inline U Bits(float value) { U bits;std::memcpy(&bits,&value,4);return bits; }
struct Trial {
    U n;
    U Id() const { return n*9721u+1; }
    bool Visible() const { return (n&1)!=0; }
    bool Current() const { return (n&2)!=0; }
    float Alpha() const { return (n%7)*.1375f; }
    U Color() const { return n*0x1000101u; }
    std::string Font() const { return n&4?"Arial":"The count font of a large strategic label"; }
    std::string Sound() const { return n&8?"roll"+std::to_string(n):"Interface_Rollover_Clump"; }
    std::string Texture(U slot) const {
        return std::string(n&(16u<<slot)?"Large_checkbox_texture_":"tx")+std::to_string(slot);
    }
    Geometry Bounds(bool label) const {
        U inset=label?6:0;
        return {10+inset,50+n%24-inset,U(-7)+inset,24+(n/7)%29-inset,n,n*7,Bits(label?.6f:-.3f)};
    }
};
inline void Report(const char* name,int order,int user,bool skip,bool secondary,bool visible,
                   const Geometry& bounds) {
    std::printf("%s %d %d %d%d%d",name,order,user,skip,secondary,visible);
    for (U value:bounds) std::printf(" %x",value);
}
inline void Action(U key,const char* name,const char* argument) {
    std::printf(" %u=%s(%s)",key,name,argument);
}
inline void Label(const char* key,U color,int h,int v) { std::printf(" %s %x %d %d",key,color,h,v); }
inline void Box(int w,int h,U alpha) { std::printf(" %d %d %x",w,h,alpha); }

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::strtoul(argv[1],nullptr,10):4096;
    for (U i=0;i<n;++i) {
        Host host(Trial{i});
        host.Create();
        host.Dump();
        host.Remove();
        std::putchar('\n');
    }
    return 0;
}
} // namespace strategicmarkers

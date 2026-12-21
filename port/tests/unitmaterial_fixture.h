#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <string>
#include <utility>

namespace unitmaterial {
using U=uint32_t;
static U serial,requested,binding;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Field(const char* s) {
    std::putchar('|');
    for (auto* p=s;*p;++p)
        if (static_cast<unsigned char>(*p)<32) std::printf("%%%02x",unsigned(*p));
        else std::putchar(*p);
}
inline void Flags(U a,U b=0,U c=0) { std::printf(" %x,%x,%x",a,b,c); }
inline bool Blend() { return serial&64; }
inline bool Alpha() { return serial&128; }
inline U Load(const char* path,bool watcher,bool fallback) {
    Field("load"); Field(path); Flags(watcher,fallback);
    ++requested;
    return (serial%11==1 && requested==2)?0:requested;
}
inline bool Ready(U i) { Flags(71,i);return (i+serial)%5!=1; }
inline U Bind(int id,const char* name,const char* sampler) {
    Field("bind");Flags(U(id));Field(name);Field(sampler);
    return binding++;
}
struct Input {
    std::array<std::string,20> text;
    int ordinal;
    bool watcher;
    Input() {
        static constexpr const char* macros[]={
            "", "a", "ambient_lighting,glow", "   test = Mixed Case  , a=,  trim  ,",
            "FOG, foo=1=3,,\tnorMAl_MAP=0, a, A,=v", "ANIM_UVR=0,TEAM_COLOR=1",
            "z_pass=0", "max_depth", "anim_UVr, z_pass,MAX_Depth",
            "MAX_DEPTH, z_pass, ANIM_UVR", "z_pass,anim_uvr,max_depth", ",,",
            "X,A very long name with space  = trim ME  ,\n y = -1.0 ",
            "glow, diffuse_lighting,TEAM_COLOR", "SPECULAR_LIGHTING=1, FOG=0", "wind_sway , leaf_sway"
        };
        for (U i=0;i<8;++i) {
            if ((serial>>i)&1) text[i*2]="/model/surface_"+std::to_string(i)+".dds";
            if (serial%13) text[i*2+1]="Sampler"+std::to_string(i);
        }
        text[16]=serial%7?"/effects/unit.hlsl":"";
        text[17]=serial%5?"Unit":"Alternate";
        text[18]=macros[(serial/256+serial%255)%std::size(macros)];
        text[19]=serial%3?"DefaultState":"DifferentStateName";
        ordinal=int(serial%4)-1;
        watcher=serial&1;
    }
};
template<class Run>
int Loop(int argc,char** argv,Run run) {
    auto count=argc>1?U(std::atoi(argv[1])):4096;
    for (serial=0;serial<count;++serial) {
        requested=binding=0;
        std::printf("%u",serial);
        run(Input{});
        std::putchar('\n');
    }
    return 0;
}
} // namespace unitmaterial
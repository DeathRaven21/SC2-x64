#pragma once
#include "meshactor_fixture.h"
#include <array>

namespace meshbind {
using namespace scmtest;
constexpr U MaxSets=4,MaxMaterials=3;
inline U requests;
inline U SetCount() { return 1+trial%MaxSets; }
inline U Count(U set) { return 1+(trial/3+set)%MaxMaterials; }
inline U Ordinal(U set,U mat) { return 16+set*4+mat; }
inline bool Override() { return trial&8; }
inline U Ordinal() { return 200+trial; }
inline U Lighting(U i) { return (trial&(1u<<(i+4))) ? 251+i : 0; }
inline std::array<std::string,20> Fields(U set,U mat) {
    U index=Ordinal(set,mat);
    std::array<std::string,20> fields;
    for (U i=0;i<8;++i) {
        if ((index+trial) & (1u<<i)) fields[i*2]="/tex"+std::to_string(i);
        fields[i*2+1]="Sampler"+std::to_string(i);
    }
    fields[16]="/unit_"+std::to_string(index)+".hlsl";
    fields[17]="Pass"+std::to_string(set);
    constexpr const char* options[]={"","MAX_DEPTH","ANIM_UVR","Z_PASS",
        "anim_uvr=1, Z_pass=0","FLAG, FLAG,","z_pass, max_depth","a = b, xyz"};
    fields[18]=options[(trial+index)%8];
    fields[19]="State"+std::to_string(mat);
    return fields;
}
inline U Texture(bool deferred,const char* path,bool watcher,bool fallback) {
    ++requests;
    std::printf(" %c%s%u%u",deferred?'d':'l',path,watcher,fallback);
    Check(requests<250);
    return (requests+trial)%11 ? requests : 0;
}
inline void Material(const char* file,const char* technique,const char* state,
                     U mode,U ordinal,U blend,U alpha,U animate,U start,U indices,U first,U count) {
    std::printf(" {%s,%s,%s:%x/%x/%u%u%u/%x/%x/%x/%x",file,technique,state,
                mode,ordinal,blend,alpha,animate,start,indices,first,count);
}
inline void Geometry() {
    Generate(trial);
    auto* h=file.data();
    if (Get(h+4)<=5) return;
    for (U i=0;i<Get(h+52);++i) {
        auto* part=h+Get(h+48)+20*i;
        U skipped=i%(Get(h+32)/3);
        Put(part+4,Get(h+32)/3-skipped);
        Put(part+8,skipped*3);
        Put(part+12,skipped);
        Put(part+16,Get(h+24)-skipped);
    }
}
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1 ? U(std::atoi(argv[1])) : 512;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        requests=0;
        Geometry();
        Driver{}.Test();
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace meshbind

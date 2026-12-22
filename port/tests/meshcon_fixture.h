#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace meshcon {
using U=std::uint32_t;
struct Variable { const char* name; char type; };
constexpr Variable variables[]{
    {"ren_MeshSkinned",'b'},
    {"ren_MeshStatic",'b'},
    {"ren_MeshDissolve",'f'},
    {"ren_MeshDissolveCutoff",'f'},
    {"ren_MaxHiresMaterials",'i'},
    {"ren_MaxLoresMaterials",'i'},
    {"ren_ShowMeshMaterialsList",'b'},
    {"ren_allowMeshMaterialLoading",'b'},
    {"ren_allowMeshMaterialStreaming",'b'},
    {"mem_lowMemoryLimitLower",'i'},
    {"mem_lowMemoryLimitPad",'i'},
    {"ren_forceLODLevel",'i'},
    {"ren_LODReduction",'i'},
    {"ren_ShowMaxBoneWeightCounts",'b'},
    {"mesh_Rebatch",'c'}
};

inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Output(const char* text) { std::printf("> %s\n",text); }

template<class T> int Run(int argc,char** argv) {
    T host;
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (auto& v:variables) host.Describe(v.name);
    host.Report();
    U seed=0x9ee3d0;
    for (U i=0;i<count;++i) {
        auto& v=variables[i%(sizeof variables/sizeof *variables)];
        seed=seed*1664525+1013904223;
        const char* args[]={"true","false","True","TRUE","trueX","t","on","off","1","0","tog"};
        char line[160];
        switch (v.type) {
        case 'b': std::snprintf(line,sizeof line,"%s %s",v.name,args[(seed>>17)%11]); break;
        case 'f': std::snprintf(line,sizeof line,"%s %d.125",v.name,int(seed%61)-9); break;
        case 'i': std::snprintf(line,sizeof line,"%s %d",v.name,int(seed%37)-7); break;
        default: std::snprintf(line,sizeof line,"%s true false",v.name); break;
        }
        host.Execute(line);
        if (i%19==0) host.Execute(i%2?"mesh_Rebatch true":"mesh_Rebatch true false true");
        if (i%4==0) {
            std::snprintf(line,sizeof line,"mesh_Rebatch %s %s",args[(i/4)%11],args[(i/44)%11]);
            host.Execute(line);
        }
        host.Report();
    }
    return 0;
}
} // namespace meshcon

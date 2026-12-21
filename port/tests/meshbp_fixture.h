#pragma once
#include "blueprint_vm.h"
#include "blueprint_catalog.h"
#include <algorithm>
#include <unordered_set>

namespace meshbp {
using bptest::Check;
inline std::unordered_set<std::string> paths;
inline std::string trace;
inline bool binary;
inline unsigned hits,misses;

inline void ReadManifest() {
    auto word=[]() {
        uint32_t value;
        Check(std::fread(&value,4,1,stdin)==1);
        return value;
    };
    unsigned count=word(),remaining=(16u<<20)-4;
    Check(count>0 && count<=65536);
    while (count--) {
        unsigned n=word();
        Check(n>0 && n<=4096 && n+4<=remaining);
        remaining-=n+4;
        std::string path(n,'\0');
        Check(std::fread(path.data(),1,n,stdin)==n && path.front()=='/' && path.find('\0')==path.npos);
        paths.insert(std::move(path));
    }
}
inline std::string Resolve(const char* name) {
    std::string key=name;
    for (auto& c:key) {
        if (c=='\\') c='/';
        if (c>='A' && c<='Z') c+=32;
    }
    bool found;
    if (binary) {
        found=paths.count(key);
        auto dot=key.rfind('.');
        if (!found && dot!=key.npos) found=paths.count(key.insert(dot,".win"));
    } else found=key.find("missing")==key.npos && key.find("_mask.")==key.npos;
    (found ? hits : misses)++;
    trace+=found ? "+" : "-";
    trace+=name;
    trace+="\n";
    return found ? "physical-path-unused" : "";
}
inline std::string ResolveName(std::string s) {
    trace+="resolve("+s+")";
    if (s.compare(0,2,"~/")==0) s.replace(0,2,"/catalog/");
    return s;
}

void Setup();
void Finish();
void Archive(int n);
std::string Apply(bptest::Environment& env,const std::string& source);

inline std::string Input(int i) {
    int count=i%5;
    std::string s=i%3 ? "{LODReduceImmune=true,UniformScale=0.625,SortOrder=-2,CastShadow=false,"
        "ClippedByWater=true,DrawAfterWater=true,ReflectInWater=false,IconFadeInZoom=13,"
        "ShowIconInStrategicMode=false,LODs={" : "{LODs={";
    for (int j=0;j<count;++j) {
        if (!j && i%2) s+="{MeshName='../other/Mesh_blue.scm',LODCutoff=97.25,MaterialSets={";
        else s+="{MaterialSets={";
        int sets=(i+j)%4;
        if (i==6) sets=59;
        if (i==11) sets=1;
        for (int k=0;k<sets;++k) {
            s+="{Index="+std::to_string((i+7*k)%5-2)+",Name='set"+std::to_string(k)+"',Materials={";
            int materials=i==11 ? 63 : (k+i)%4;
            for (int m=0;m<materials;++m) {
                s+="{Index="+std::to_string((m*7+i)%9-4)+",ShaderPrefix='Unit_"+std::to_string(m)+"',";
                if ((m+i)%3==1) s+="DiffuseName='a.dds',NormalName='n.dds',MaskName='/p/mask.dds',"
                    "TeamName='./team.dds',RampName='../ramp.dds',EffectName='e.dds',ShaderFile='fx/t.hlsl',"
                    "DiffuseSampler='ds',NormalSampler='ns',MaskSampler='ms',TeamSampler='ts',"
                    "RampSampler='rs',EffectSampler='es',ShaderState='Alternate',ShaderMacros='light, fog',";
                if (m%2) s+="DetailName='detail.dds',DetailSampler='detail',DamageName='d.dds',DamageSampler='d',";
                s+="},";
            }
            s+="}},";
        }
        s+="}},";
    }
    return s+"}}";
}
inline int Run(int argc,char** argv) {
    binary=bptest::InputMode(argc,argv);
    if (binary) ReadManifest();
    Setup();
    const int n=argc>1 ? std::atoi(argv[1]) : 192;
    {
        bptest::Environment env;
        if (binary) {
            std::string path,kind;
            while (env.Next(path,kind)) {
                if (kind!="MeshBlueprint") return 3;
                std::replace(path.begin(),path.end(),'\\','/');
                bptest::Print(Apply(env,"/"+path),true);
            }
            std::fprintf(stderr,"Mesh probes %u hits, %u misses\n",hits,misses);
        } else {
            const char* names[]{"~/dir/A_mesh.bp","/data/unit_mesh.bp","/data/missing_mesh.bp",
                                "plain.bp","/dir_x/noextension","/dir/long_name_with_underscores_mesh.bp"};
            for (int i=0;i<n;++i) {
                env.Synthetic(Input(i));
                bptest::Print(Apply(env,names[i%6]),false);
            }
        }
    }
    if (!binary) Archive(n);
    Finish();
    return 0;
}
} // namespace meshbp

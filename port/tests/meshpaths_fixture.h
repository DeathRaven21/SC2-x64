#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace meshpaths {
using U=std::uint32_t;
using Paths=std::array<std::string,4>;
inline U trial,probes;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::string Resolve(const char* path) {
    std::printf(" [%s]",path);
    unsigned i=probes++;
    if (!*path || ((trial>>i)&1)==0) return {};
    return (i&1)?"packed:resolved/long/path.dds":"ok";
}
template<class T> int Run(int argc,char** argv) {
    T host;
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        bool standard=trial%4==0;
        std::string dir=trial%8?"/maps/sample":"/maps/with.dots/";
        std::string prefix=dir+(dir.back()=='/'?"lighting/":"/lighting/");
        Paths paths{"/textures/environment/defaultenvcube.dds","/textures/lights/Default_Light_Ramp.dds",
                    prefix+"pcloud_up.dds",prefix+"pcloud_down.dds"};
        if (!standard) {
            const char* custom[]={"","no_extension","alpha..","nested/pcloud_down.dds",
                "/maps/sample/unknown.win.dds","C:\\test\\path.BMP",".dds","/maps/x.y/n",
                "/textures/environment/DeepSkyCube.DDS","x.Y.tga","a\\b.c\\D"};
            U i=0;
            for (auto& name:paths) {
                name=custom[(trial+i*3)%11];
                ++i;
            }
        }
        std::printf("%u",trial);
        probes=0;
        auto output=host.Set(paths,standard?dir.c_str():nullptr);
        for (const auto& name:output) std::printf(" <%s>",name.c_str());
        std::puts("");
    }
    return 0;
}
} // namespace meshpaths

#pragma once
#include "terrainview_fixture.h"

namespace terrainrnm {
using namespace mapdata;
inline U serial,queries,changes;
inline void Metadata(const char* name,const char* group,const char* help) {
    std::printf("%s %s %s\n",name,group,help);
}
inline bool Exists(const char* name) {
    bool found=(serial+(++queries))%4!=0;
    std::printf("find(%s)=%d ",name,int(found));
    return found;
}
inline U Request(const char* name) {
    std::printf("load(%s) ",name);
    return 1000+(++changes);
}
inline void Upload(U id) { std::printf("upload %u ",id); }
template<class Host> int Run(int argc,char** argv) {
    Host host;
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):512;
    Reader reader;
    for (U i=0;i<n;++i) {
        serial=i;queries=changes=0;
        terrainview::Generate(reader,i);
        File file(reader);
        std::int64_t ticks=0;
        U bytes=0;
        Check(!file.Load("terrain",ticks,bytes) && file.Count()==2);
        std::printf("%u ",i);
        auto scene=host.Open(file);
        static const char* replacements[]={
            "'light','evening'","'rnm','dark'","'l','L'","'','prefix-longer-than-inline-'",
            "'_1','_dusk'","'light',''","'_','__'","'dds','tga'","'maps','other'",
            "'LIGHT','noop'","'0',42","'',''","'light','light'","'textures','ignored'"
        };
        for (U j=0;j<3;++j) {
            auto args=replacements[(i+j*5)%std::size(replacements)];
            host.Change("ChangeTerrainRNMSet("+std::string(args)+")");
            scene.Trace();
        }
        std::puts("");
    }
    return 0;
}
} // namespace terrainrnm

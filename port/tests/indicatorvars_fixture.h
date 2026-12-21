#pragma once
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iterator>

namespace indicatorvars {
struct Setting { const char* name; bool floating; };
inline constexpr Setting settings[]={
    {"UI_RenResources",false},
    {"UI_ResourceLODCutoff",true},
    {"ui_ResourceSize",true},
    {"ren_SelectionMeshes",false},
    {"ren_CullVolume",false},
    {"ren_InterpolatedSphere",false},
    {"ren_RenderSpatialDB",false},
    {"ren_SessionSpatialDB",false},
    {"cam_Free",false},
    {"ui_RenderIconOverlays",false},
    {"ui_FootprintMinThickness",true},
};

inline void Show(unsigned i,const void* data) {
    std::uint32_t bits=0;
    std::memcpy(&bits,data,settings[i].floating?4:1);
    std::printf("%08x ",bits);
}

template<class Read,class Exec>
int Check(int argc,char** argv,Read read,Exec execute) {
    unsigned count=argc>1?std::atoi(argv[1]):256;
    for (unsigned n=0;n<std::size(settings);++n) read(n,true);
    for (unsigned i=0;i<count;++i) {
        char cmd[96];
        for (unsigned j=0;j<std::size(settings);++j) {
            const auto& item=settings[j];
            if (item.floating)
                std::snprintf(cmd,sizeof cmd,"%s %d.%s",item.name,int((i+11*j)%75)-14,i%3?"875":"00");
            else std::snprintf(cmd,sizeof cmd,"%s %s",item.name,(i>>(j%8))&1?"true":"false");
            execute(cmd);
            read(j,false);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace indicatorvars

#pragma once
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <cstring>

namespace iconvars {
struct Setting { const char* name; char type; };
inline constexpr Setting settings[]={
    {"ui_RenderIcons",'b'},
    {"ui_NisRenderIcons",'b'},
    {"ui_StrategicIconBlinkRate",'f'},
    {"ui_StrategicIconBlinkDuration",'f'},
    {"ui_AlwaysRenderStrategicIcons",'b'},
    {"ui_IconSize",'f'},
    {"ui_ClumpingIcons",'b'},
    {"ui_ClumpShowIconsAtZoom",'b'},
    {"ui_ClumpingAlphaModifier",'f'},
    {"ui_ClumpingZoomDist",'f'},
};

inline void Show(unsigned i,const void* data) {
    std::uint32_t bits=0;
    std::memcpy(&bits,data,settings[i].type=='b'?1:4);
    std::printf("%08x ",bits);
}

template<class Read,class Exec>
int Check(int argc,char** argv,Read read,Exec execute) {
    unsigned count=argc>1?std::atoi(argv[1]):256;
    for (unsigned n=0;n<std::size(settings);++n) read(n,true);
    for (unsigned i=0;i<count;++i) {
        char cmd[96];
        for (unsigned j=0;j<std::size(settings);++j) {
            auto& item=settings[j];
            if (item.type=='b') std::snprintf(cmd,sizeof cmd,"%s %s",item.name,(i+j)&1?"true":"false");
            else if (item.type=='f')
                std::snprintf(cmd,sizeof cmd,"%s %d.%s",item.name,int((i+11*j)%75)-14,i%3?"875":"00");
            else std::snprintf(cmd,sizeof cmd,"%s %u",item.name,(i*13337373u+j*93241u)|0xff000000u);
            execute(cmd);
            read(j,false);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace iconvars

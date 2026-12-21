#pragma once
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <cstring>

namespace lifebarvars {
struct Setting { const char* name; char type; };
inline constexpr Setting settings[]={
    {"ui_lifebarHeight",'f'},
    {"ui_LifebarWidth",'f'},
    {"ui_LifebarLOD",'f'},
    {"ui_LifebarOffset",'f'},
    {"ui_RenderUnitBars",'b'},
    {"ui_NisRenderUnitBars",'b'},
    {"ui_ForceLifbarsOnEnemy",'b'},
    {"ui_RenderCustomNames",'b'},
    {"ui_CustomNameColor",'u'},
    {"ui_CustomNameFontSize",'i'},
    {"ui_CutsomNameFont",'s'},
    {"ui_RenderSelectionSetNames",'b'},
    {"ui_SelectionSetNamesColor",'u'},
    {"ui_FuelEmptyBlinkRate",'f'},
    {"ui_LifeBarGoodColor",'u'},
    {"ui_LifeBarMedColor",'u'},
    {"ui_LifeBarBadColor",'u'},
    {"ui_LifeBarGoodCutoff",'f'},
    {"ui_LifeBarBadCutoff",'f'},
    {"ui_FuelBarColor",'u'},
    {"ui_FuelWarningColor",'u'},
    {"ui_ShieldBarColor",'u'},
    {"ui_ProgressBarColor",'u'},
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
            else if (item.type=='i') std::snprintf(cmd,sizeof cmd,"%s %u",item.name,8+i%20);
            else if (item.type=='s') std::snprintf(cmd,sizeof cmd,"%s %s",item.name,i%2?"Arial":"Calibri");
            else std::snprintf(cmd,sizeof cmd,"%s %u",item.name,(i*13337373u+j*93241u)|0xff000000u);
            execute(cmd);
            read(j,false);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace lifebarvars

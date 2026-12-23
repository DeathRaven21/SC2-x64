#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

namespace hudtipvars {
using U=std::uint32_t;
inline constexpr const char* names[]{"ui_ToolTipHoverTime","ui_ToolTipRenderOffset","ui_ToolTipScreenCheck"};
template<class Probe> int Run(int argc,char** argv) {
    Probe p;
    for (const char* name:names) p.Describe(name);
    p.Dump();
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) {
        char text[100];
        if (i%7==1) std::snprintf(text,sizeof text,"%s 0",names[i%3]);
        else if (i%7==5) std::snprintf(text,sizeof text,"%s = -2.5",names[i%3]);
        else std::snprintf(text,sizeof text,"%s %d.%03d",names[i%3],i%17,(i*47)%1000);
        p.Execute(text);
        p.Dump();
    }
    return 0;
}
} // namespace hudtipvars

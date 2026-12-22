#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace debugmenu {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* names[]={"PopupCreateUnitMenu","PathDebug"};
constexpr const char setup[]=R"(
trace=''
function LOC(x) return 'ui '..x end
function import(path)
    trace=trace..'['..path..']'
    return {
        CreateUI=function(...) trace=trace..'+'..select('#',...) end,
        DestroyUI=function(...) trace=trace..'-'..select('#',...) end,
        CreateDialog=function(x,y,...)
            trace=trace..string.format('%d %d %d',x*8,y*8,select('#',...))
            return 42
        end
    }
end
)";
inline void Message(const char* line) { std::printf(" {%s}",line); }
template<class Runner> int Run(int count) {
    Runner h;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        const float x=float((i*1693)%65191-12013)*.125f;
        const float y=float((i*833)%30463-1761)*.125f;
        h.Visit(i%4!=1,x,y,"PopupCreateUnitMenu ignored");
        for (int j=0;j<i%4;++j) h.Visit(i%5!=1,x,y,"pathdebug");
        h.Visit(i%3!=1,y,-x,"popupcreateunitmenu");
        std::puts("");
    }
    return 0;
}
} // namespace debugmenu

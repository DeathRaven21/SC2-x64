#pragma once
#include "float_fixture.h"
#include <string>

namespace targetlua {
using U=std::uint32_t;
inline void Check(bool ok,const char* file=__builtin_FILE(),int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"target check failed in %s on line %d\n",file,line);
        std::abort();
    }
}
inline void Binding(const char* name,const char* category,const char* help) {
    std::printf("%s [%s] [%s]\n",name,category,help);
}
constexpr char setup[]=R"(
actor={}
function display(t)
    local text=t.Type
    if rawget(t,"Entity") then text=text..":"..tostring(t.Entity==actor) end
    if rawget(t,"Position") then
        local p=t.Position
        if t==output then assert(p.x==p[1] and p.y==p[2] and p.z==p[3]) end
        text=text..":"..p[1].."/"..p[2].."/"..p[3]
    end
    return text
end
)";
inline std::string Script(U i) {
    constexpr const char* inputs[]={
        "AITarget(actor)","AITarget(v)","AITarget(nil)","AITarget(5)","AITarget(false)",
        "{Type='Ground',Position=v}","{Type='AITARGET_Ground',Position=v}",
        "{Type='entity',Entity=actor}","{Type='None'}","{Type='unknown'}",
        "{Type='AITARGET_Entity',Entity=actor}","{Type='gROunD',Position=v}",
        "{Type='2',Position=v}","{Type='None|Ground',Position=v}","{Type='3'}",
        "setmetatable({Type='None'},{__index=function() error('unexpected lookup') end})"};
    char buf[256];
    std::snprintf(buf,sizeof buf,"v={%d,%d,%d} input=%s result=display(input)",
                  int(i)-127,int((31*i)%91)-45,int(i%73),inputs[i%16]);
    return buf;
}
inline void Show(const std::string& text,const U* words,bool attached) {
    Check(words[6]==~0u && !(words[7]&255));
    std::printf("%s %u %u %08x %08x %08x\n",text.c_str(),words[0],U(attached),words[3],words[4],words[5]);
}
template<class Driver> int Run(int count) {
    Driver driver;
    for (U i=0;i<U(count);++i) driver.Step(Script(i));
    return 0;
}
} // namespace targetlua

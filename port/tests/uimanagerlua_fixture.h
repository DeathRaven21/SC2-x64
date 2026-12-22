#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <string>

namespace uimanagerlua {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Trial {
    U i,heads,events,step=0;
    explicit Trial(U n) : i(n),heads(n%8),events((n/8)%9) {}
    bool Live() const { return i%11!=0; }
    bool Change() const { return events && heads && step==1 && (i%3); }
    U Initial(U j) const { return (i+j)%4; }
    std::string Script() const {
        const char* alpha[]={"","nil","true","false","{}","-0","'12.25'","'3bad'","0.1111","-3.75","16.125"};
        std::string shader="'"+std::string((i/13)%80,'a')+"'";
        if (i%5==1) shader="nil";
        if (i%5==2) shader="-12.5";
        if (i%5==3) shader="'two\\000parts'";
        return "assert(SetCursorShader("+shader+")==nil)\n"
               "assert(SetUIControlsAlpha("+alpha[(i/4)%11]+")==nil)\n"
               "assert(FlushEvents()==nil)\n"
               "local before='known'\n"
               "local x,y=GetXboxScreenHeight()\n"
               "local a,b=GetXboxScreenHeight(909)\n"
               "local u,v=GetXboxScreenHeight('a','b','c')\n"
               "result=tostring(GetUIControlsAlpha())..':'..tostring(UseNewUI())..':'..tostring(UseNewFrontend())"
               "..':'..type(x)..':'..tostring(x==before)..':'..type(y)..':'..tostring(y==before)"
               "..':'..tostring(a==GetXboxScreenHeight)..':'..b..':'..u..v";
    }
    bool Pending() const {
        std::printf("p%u ",step);
        return step<events;
    }
};
template<class Host> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):2048;
    Host h;
    for (U i=0;i<n;++i) {
        Trial t(i);
        std::printf("%u ",i);
        h.Test(t);
        Check(t.step==(t.Live()?t.events:0));
        std::puts("");
    }
    return 0;
}
} // namespace uimanagerlua
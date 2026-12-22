#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace scenefonts {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline constexpr auto source=R"(
function fill(target)
    assert(type(target)=='table' and next(target)==nil)
    local function make(source)
        local fonts={}
        for j=1,count do
            local size=source*100 + j + 0.875
            if j%5==2 then size=-(size-0.125) end
            if j%5==3 then size="22.6" end
            if j%5==4 then size=nil end
            local name="test"..(j*7%count)
            local face="Interface "..source.." at size "..j
            if j%7==0 then face="short" end
            if j%7==1 then face="font\0tail" end
            fonts[name]=setmetatable({family=face,size=size},{__index={size=777}})
        end
        fonts["TEST"]= {family="Case",size=22}
        fonts[""]= {family="blank",size=0}
        fonts["Long key for interface font"]= {family=321,size=33.75}
        fonts[27]={family="Numeric",size=5}
        return fonts
    end
    target.Fonts=make(1+offset)
    target.Fonts_FR=make(2+offset)
    target.Fonts_US=make(3+offset)
    target.Fonts_ZZ={}
    target["Fonts_very long language key"]=make(4+offset)
    setmetatable(target,{__index={Fonts_XX=make(5+offset)}})
end
)";
inline bool script;
inline bool Load(const char* path) {
    Check(!std::strcmp(path,"/ui/fonts/fonts.lua"));
    std::printf(" script%d",int(script));
    return script;
}
inline void Font(const char* face,int size) { std::printf(" [%s]%d",face,size); }
template<class Probe> int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):256;
    Probe p;
    p.Eval(source);
    constexpr const char* names[]={"US","XX","FR","fr","very long language key","ZZ"};
    for (U i=0;i<trials;++i) {
        std::printf("%u",i);
        p.Begin();
        for (U pass=0;pass<2;++pass) {
            U n=pass?i%37:i%23;
            script=(i+pass)%13!=0;
            p.Eval("count="+std::to_string(n)+" offset="+std::to_string(pass*5));
            p.Load(names[(i+pass)%6]);
            std::printf(" %u",p.Size());
            for (auto* key:{"","TEST","Test","Long key for interface font","27","missing"})
                p.Show(key);
            for (U j=0;j<=n;++j) p.Show(("test"+std::to_string(j)).c_str());
        }
        p.End();
        std::puts("");
    }
    return 0;
}
} // namespace scenefonts
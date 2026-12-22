#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace scenescripts {
using U=unsigned;
inline void Check(bool yes) { if (!yes) std::abort(); }
inline constexpr auto setup=R"(
function fill(target,kind)
    assert(type(target)=='table' and next(target)==nil)
    local names={hello='hello, world',long='a long menu caption for localization',
                 empty='',number=101,word='word\0tail'}
    local labels={hello='nested',number=73,['']='empty key'}
    local colors={hello='Red',long='AaBbCc',empty='transparent',partial='1f2Tbc',
                  alpha='c0802040',number=456789,word='not a color'}
    if version%3==2 then
        local mt={__index=function(_,key)
            lookups=lookups+1
            if key=='generated' then return tostring(lookups) end
        end}
        setmetatable(names,mt)
        setmetatable(labels,mt)
        setmetatable(colors,mt)
    end
    names.panel=labels
    names['']=labels
    names.notatable='literal'
    if kind==0 then
        if version%7~=6 then target.ui_strings=names end
    elseif version%11~=10 then target.ui_colors=colors end
end
function start(n)
    version=n
    lookups=0
    translations=0
    if n%4==0 then LOC=nil
    else LOC=function(s) translations=translations+1 return '['..s..']' end end
end
)";
inline int File(const char* path) {
    if (!std::strcmp(path,"/lua/ui/ui_strings.lua")) return 0;
    Check(!std::strcmp(path,"/lua/ui/ui_colors.lua"));
    return 1;
}
inline U step;
inline bool Exists(const char* path) {
    int file=File(path);
    std::printf(" check%d",file);
    return (step+file*3)%8!=2;
}
inline bool Loaded(int file) {
    std::printf(" script%d",file);
    return (step+file*5)%9!=3;
}
inline void Fonts() { std::printf(" font"); }
inline void Actions() { std::printf(" actions"); }
template<class Probe> int Run(int argc,char** argv) {
    Probe p;
    U trials=argc>1?U(std::atoi(argv[1])):512;
    for (step=0;step<trials;++step) {
        std::printf("%u",step);
        p.Eval("start("+std::to_string(step)+")");
        p.Initialize();
        for (auto* group:{static_cast<const char*>(nullptr),"panel","missing","notatable",""})
            for (auto* name:{"hello","Hello","","long","number","empty","word","generated"})
                if (group || *name) std::printf(" [%s]",p.Text(name,group).c_str());
        for (auto* name:{"hello","Hello","long","alpha","number","partial","word","empty","generated",""})
            std::printf(" %08x",p.Color(name));
        Check(p.Color(nullptr)==~0u);
        p.Eval("result=lookups..'/'..translations");
        std::printf(" %s\n",p.Result().c_str());
    }
    return 0;
}
} // namespace scenescripts
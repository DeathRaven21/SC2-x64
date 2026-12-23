#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>

namespace gamecommand {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline const char* Script() {
    return R"lua(
local function start(map,perf)
    assert(type(map)=="string" and type(perf)=="boolean")
    trace = map .. ':' .. tostring(perf)
    if map=="error-map" then error("failure",0) end
    if perf then return false end
    return "result:"..map, 42
end
function import(path)
    if path=='/fixture' then return start end
    assert(path=='/lua/SinglePlayerLaunch.lua')
    return {StartCommandLineSession=start}
end
function record(value)
    result = tostring(value)
end
)lua";
}
inline void Dialog(const char* title,const char* text) {
    std::printf("%s|%s\n",title,text);
}
template<class T> int Run(int argc,char** argv) {
    const unsigned count=argc>1?unsigned(std::atoi(argv[1])):4096;
    T target;
    target.Fail();
    for (U i=0;i<count;++i) {
        std::string text((i*23)%107,'A'+i%26);
        switch (i%9) {
        case 0: text.clear();break;
        case 1: text="Name%u with spaces";break;
        case 2: text="/maps/test/"+text;break;
        case 3: text="local\\"+text+".lua";break;
        case 4: text+="/";break;
        case 5: text+="\\";break;
        case 6: text="a.b.lua";break;
        case 7: text="DEVTEST_Perf";break;
        }
        std::string path=target.Path(text.c_str());
        auto trace=target.Scenario(path.c_str(),(i&1)!=0);
        auto result=target.Direct(path.c_str(),(i&2)!=0);
        std::printf("%u [%s] %s %s\n",i,path.c_str(),trace.c_str(),result.c_str());
    }
    return 0;
}
} // namespace gamecommand

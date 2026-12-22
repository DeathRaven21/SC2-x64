#pragma once
#include "disk_fixture.h"
#include <direct.h>
#include <process.h>

namespace scenarioinfo {
using U=unsigned;
constexpr const char* begin="ScenarioInfo='caller'; seed=99; marker=200";
constexpr const char* inspect=R"lua(
assert(ScenarioInfo=="caller" and seed==99 and marker==200)
local function describe(v)
    if type(v) ~= "table" then
        local s=tostring(v)
        return type(v)..#s..":"..s
    end
    local parts={}
    for k,item in pairs(v) do
        parts[#parts+1]=describe(k).."="..describe(item)
    end
    table.sort(parts)
    return "{"..table.concat(parts,",").."}"
end
if type(probe)=="table" and probe.map then
    result="map:"..describe(probe)
elseif type(probe)=="table" then
    result=tostring(probe.id).."/"..tostring(probe.value).."/"..tostring(probe.marker)
else result=type(probe).."/"..tostring(probe) end
)lua";
template<class Reader> int Run(int argc,char** argv) {
    if (argc>3 && !std::strcmp(argv[1],"--stock")) {
        Reader reader(argv[2]);
        U n=std::atoi(argv[3]);
        for (U i=0;i<n;++i) reader.Run(("/maps/level"+std::to_string(i)+".lua").c_str());
        return 0;
    }
    U n=argc>1?std::atoi(argv[1]):512;
    auto dir="tmp_scenarioinfo_"+std::to_string(_getpid());
    Expect(!_mkdir(dir.c_str()));
    std::vector<std::string> paths;
    auto save=[&](const char* name,const std::string& code) {
        paths.push_back(dir+"/"+name);
        disk_fixture::Save(paths.back().c_str(),disk_fixture::Bytes(code.begin(),code.end()));
    };
    save("dataInit.lua","seed=47; marker=3; initialized={id='init',value=seed}");
    save("a.lua","ScenarioInfo=initialized");
    save("long_scenario_name.lua","ScenarioInfo={id='nested',value=seed+5,marker=marker}");
    save("empty.lua","marker=0");
    save("nil.lua","ScenarioInfo=nil");
    save("number.lua","ScenarioInfo=seed-2");
    save("string.lua","ScenarioInfo='short'");
    save("bool.lua","ScenarioInfo=false");
    save("parse.lua","ScenarioInfo={");
    const char* cases[]={"/maps/missing.lua","/maps/a.lua","/maps/long_scenario_name.lua",
                         "/maps/empty.lua","/maps/nil.lua","/maps/number.lua","/maps/string.lua",
                         "/maps/bool.lua","/maps/parse.lua"};
    {
        Reader reader(dir.c_str());
        for (U i=0;i<n;++i) reader.Run(cases[(i*5)%9]);
    }
    for (const auto& path:paths) Expect(!std::remove(path.c_str()));
    Expect(!_rmdir(dir.c_str()));
    return 0;
}
} // namespace scenarioinfo

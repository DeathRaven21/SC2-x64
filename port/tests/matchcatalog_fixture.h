#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace matchcatalog {
using U=unsigned;
inline U seed;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::vector<std::string> Paths() {
    if (!(seed%37)) return {};
    std::vector<std::string> paths;
    for (U i=0;i<13;++i) {
        U index=(seed+i*5)%13;
        std::string base="/maps/arena/";
        if (index==3) base.clear();
        if (index==4) base="/maps/parent/child/";
        base+="M_"+std::to_string(index);
        if (index==5) base+="_a_much_longer_name";
        if (index==6) base+="_scenario.lua_other";
        if (index==7) base+="_SCENARIO.LUA";
        else base+="_scenario.lua";
        paths.push_back(std::move(base));
    }
    paths.push_back(paths[1]);
    return paths;
}
constexpr const char* setup=R"lua(
function import(path)
    assert(path=='/lua/dataInit.lua')
    current={}
    return current
end
function scan(path,t)
    assert(t==current)
    local i=tonumber(string.match(path,'M_(%d+)'))
    local k=(seed+i)%11
    if k==5 then return end
    local kind=({'1v1','2v2','3FFA','4FFA','other','2v2','4ffa','3FFA','1v1','2v2'})[k+1]
    t.ScenarioInfo={type=k==8 and 'Skirmish' or k==9 and 'campaign' or 'skirmish',
                    x360_maptype=kind,x360_ranked=({true,false,0,1})[(seed*3+i)%5+1]}
end
function colors(t)
    local all={}
    t.GameColors={FactionColors=all}
    for f=0,3 do
        local options={}
        all[f]=options
        for i=1,(f+seed)%5 do
            options[i]={ui_flag='Faction_'..f..'/option_'..i..'_'..seed}
        end
    end
end
)lua";
inline bool Open(const char* file) {
    Check(!std::strcmp(file,"/lua/common/GameColors.lua"));
    std::printf(" *");
    return seed%17!=3;
}
inline void Entry(const char* s) { std::printf(" [%s]",s); }
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    T probe;
    probe.Script(setup);
    for (seed=0;seed<n;++seed) {
        std::printf("%u",seed);
        probe.Script("seed="+std::to_string(seed));
        probe.Scan();
        if (seed%5==1) probe.Scan();
        probe.Report();
        for (int i=-1;i<=4;++i) Entry(probe.Flag(i,int((seed+i+1)%6)-1).c_str());
        probe.Clear();
        std::puts("");
    }
    return 0;
}
} // namespace matchcatalog
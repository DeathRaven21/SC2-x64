#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace skirmishmaps {
using U=unsigned;

inline U seed=0;
inline bool Eligible(U number,U pool) {
    return (seed & (1u<<((number-1+4*pool)%8)))!=0;
}
inline U RandomSeed() { return 0x61e54da1u*seed+0x2b3c4d5eu; }
inline std::string Previous() {
    const char* ids[]{"","arena_1","arena_2","arena_3","arena_4","ARENA_2","arena_6",
                      "arena_7","unknown","a case that takes a heap allocation"};
    return ids[seed%10];
}
inline std::vector<std::string> Paths() {
    std::vector<std::string> paths;
    for (int i=1;i<=8;++i) {
        auto id="arena_"+std::to_string(i);
        paths.push_back("/maps/"+id+"/"+id+"_scenario.lua");
    }
    return paths;
}

constexpr const char* script=R"lua(
function LOC(key) return string.gsub(key,'^<LOC .->','') end
function import(path)
    if path=="/lua/common/patchable_metadata.lua" then return metadata end
    current={}
    doscript(path,current)
    return current
end
function doscript(path,env)
    if path=='/lua/dataInit.lua' or path=='/lua/ui/lobby/lobbyOptions.lua' or
       path=='/lua/ui/lobby/aitypes.lua' then return end
    local i=tonumber(string.match(path,'arena_(%d)'))
    local id='arena_'..i
    local size=256*2^((seed+i)%3)
    local slots=(seed+i)%7+2
    local armies,positions,markers={},{},{}
    for n=1,slots do
        local name='ARMY_'..n
        local x=(seed*73+i*13+n*31)%205+11.75
        local z=(seed*61+i*7+n*19)%203+15.25
        local p={x,18,z}
        armies[n]=name positions[name]=p markers[name]={position=p}
    end
    if string.find(path,'_save') then
        env.Scenario={MasterChain={_MASTERCHAIN_={Markers=markers}}}
        return
    end
    local info={type=i==8 and 'campaign' or 'skirmish',
        name='<LOC synthetic>'..string.char(65+(i*5+seed)%7)..' battlefield '..seed,
        description=id,map='/maps/'..id..'/'..id..'.scmap',size={size,size},
        starts=true,x360_name='controller',Configurations={standard={teams={{name='FFA',armies=armies}}}}}
    if i>1 then info.mappack=i-1 end
    if (seed+i)%3~=2 then info.StartPositions=positions end
    env.ScenarioInfo=info
end
)lua";

inline void Header(const std::string& id,const std::string& name,const std::string& path,
                   const std::string& save,const std::string& mapshot,const std::string& minimap,
                   int width,int height,int pack,U count) {
    std::printf("%s %s %s %s %s %s %d %d %d %u ",id.c_str(),name.c_str(),path.c_str(),
                save.c_str(),mapshot.c_str(),minimap.c_str(),width,height,pack,count);
}
inline void Start(const std::string& army,int x,int z) {
    std::printf("%s %d %d ",army.c_str(),x,z);
}
template<class Client> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):256;
    Client view;
    view.Empty();
    view.Script(script);
    for (int i=0;i<n;++i) {
        seed=U(i);
        std::string ranked,unranked;
        for (U n=1;n<=7;++n) {
            if (Eligible(n,0)) ranked+="'ARENA_"+std::to_string(n)+"',";
            if (Eligible(n,1)) unranked+="'arena_"+std::to_string(n)+"',";
        }
        view.Script("seed="+std::to_string(i)+" metadata={pc_ranked_maps={season_02={"+
                    ranked+"}},pc_unranked_maps={launch={"+unranked+"}}}");
        view.Read();
        view.Select();
        std::putchar('\n');
    }
    return 0;
}
} // namespace skirmishmaps

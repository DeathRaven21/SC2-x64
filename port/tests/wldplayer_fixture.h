#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace wldplayer {
using U=std::uint32_t;
inline void Check(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"wldplayer at %u\n",line);
        std::abort();
    }
}
inline constexpr auto shared=R"lua(
__active_mods='original'
calls=0
function import(path)
    assert(path=='/lua/system/mods.lua')
    return {GetCampaignModsForSession=function(...)
        calls=calls+1
        return {kind='campaign',n=select('#',...)}
    end}
end
)lua";
inline constexpr auto summarize=R"lua(
local mods=__active_mods
result=tostring(calls)..','..type(mods)
if type(mods)=='table' then result=result..','..mods.kind..','..mods.n end
)lua";
inline constexpr auto game=R"lua(
__active_mods='game'
function import() error('campaign mods use the shared UI state') end
)lua";
inline constexpr auto inspect=R"lua(
result=__active_mods..','..tostring(scenario.type)..','..tostring(scenario.seed)
)lua";
struct Case {
    U i;
    U Focus() const { return !((i/3)%4) ? ~0u:i%4; }
    U Armies() const { return (i*5+1)%9; }
    U Index() const { return i%3; }
    bool Replay() const { return (i%13)==3 || (i%13)==5; }
    bool Flag24() const { return (i&1)!=0; }
    bool Flag26() const { return (i&2)!=0; }
    bool Flag88() const { return (i&4)!=0; }
    bool Bets() const { return (i&8)!=0; }
    int Width() const { return 64<<int(i%2); }
    int Height() const { return 64<<int((i/2)%2); }
    std::string Scenario() const {
        static constexpr const char* types[]{"campaign","Campaign","skirmish","foo",""};
        static constexpr const char* opts[]{"nil","{}","{AllowObservers=true}","{AllowObservers=false}",
                 "{AllowObservers=0}","{AllowObservers='false'}","false","{AllowObservers={}}"};
        return "template={type='"+std::string(types[i%5])+"',Options="+opts[(i/5)%8]+
            ",seed="+std::to_string(i*113u+1)+"}";
    }
    template<class Map> void SetMap(Map& map) const {
        for (int z=0;z<map.Height();++z)
            for (int x=0;x<map.Width();++x)
                map.Data()[z*map.Width()+x]=std::uint16_t(100+i*37+x*5+z*9);
        map.UpdateRanges({0,0,Width(),Height()});
    }
};
inline void Describe(U armies,U source,U flags,U focus,U local,const void* center,
                     const std::string& menu,const std::string& player) {
    U xyz[3];
    std::memcpy(xyz,center,sizeof xyz);
    std::printf("%u %u %08x %u %u %08x %08x %08x %s %s\n",
        armies,source,flags,focus,local,xyz[0],xyz[1],xyz[2],menu.c_str(),player.c_str());
}
template<class Test> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U n=argc>1 ? U(std::atoi(argv[1])):128;
    Test host;
    for (U i=0;i<n;++i) host.Session(Case{i});
    return 0;
}
} // namespace wldplayer

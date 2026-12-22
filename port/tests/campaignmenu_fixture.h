#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace campaignmenu {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"campaign menu at %d\n",line);std::abort(); }
}
inline constexpr char setup[]=R"(
function import(name)
    assert(name=='/lua/ui/campaign/campaign_info.lua')
    local cues={launch='launch_'..i}
    if i%3==0 then cues.select='frontend' end
    if i%3==1 then cues.select='long frontend sound from another campaign' end
    if i%7==0 then cues={} end
    return {CampaignInfo={ops_per_faction=i%14-2.75,sounds=cues}}
end
)";
struct Case {
    U i;
    bool Controller() const { return i&1; }
    bool Active(int which) const { return i&(2u<<which); }
    bool Visible(int which) const { return i&(8u<<which); }
    bool Wheel() const { return i%5!=0; }
};
inline void Add(const char* name,U id) { std::printf(" +%s=%u",name,id); }
inline void Drop(const char* name) { std::printf(" -%s",name); }
inline void Load(const char* name,const char* file) { std::printf(" %s(%s)",name,file); }
inline void Remove(const char* name) { std::printf(" !%s",name); }
inline void Hide(int id) { std::printf(" hide%d",id); }

template<class Probe> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):512;
    Probe probe;
    for (int i=0;i<count;++i) {
        probe.Start(Case{U(i)});
        probe.Verify();
        probe.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace campaignmenu

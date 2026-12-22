#pragma once
#include "campaignprogress_fixture.h"
#include <array>

namespace campaignflow {
using campaignmenu::Check;
using campaignmenu::U;
using campaignprogress::controls;
inline constexpr const char* names[]{"label_title","faction_logo","g_campaign","g_rings","skip_nis_check"};
inline constexpr auto setup=R"(
function build(i)
    local p={}
    if i%4==0 then p.NoNis=false end
    if i%4==1 then p.NoNis=true end
    profile={profiles={[1]=p}}
    if i%7==2 then profile.profiles={} end
    if i%7==3 then profile=nil end
    local s={}
    for j,f in ipairs({'UEF','Cybran','Illuminate','Tutorial'}) do
        s[f]={gamepad={title='title '..f,logo='logo '..f}}
        if i%13==1 then s[f].gamepad.title=nil end
        if i%13==2 then s[f].gamepad.logo=nil end
        if i%13==3 then s[f].gamepad=nil end
    end
    s.ops_per_faction=1
    s.sounds={select='pick'}
    info=s
end
function import(name)
    if name=='/lua/ui/campaign/campaign_info.lua' then return {CampaignInfo=info} end
    if name=='/lua/user/prefs.lua' then return {GetCurrentProfile=function() return {campaign={}} end} end
    if name=='/lua/ui/campaign/campaignmanager.lua' then return {campaignSequence={}} end
    error(name)
end
function LOC(x) return 'L_'..x end
)";
struct Case : campaignmenu::Case {
    bool Has(int j) const { return (i/2+j)%9!=0; }
    bool Session() const { return i%3==1; }
    bool Current() const { return i&8; }
    bool Reset() const { return i%5==0; }
    const char* Faction() const {
        constexpr auto factions=std::array<const char*,4>{"UEF","Cybran","Illuminate","Tutorial"};
        return factions[(i/2)%4];
    }
    std::string Script() const { return "build("+std::to_string(i)+")"; }
};
inline void Focus(const char* name) { std::printf(" focus(%s)",name?name:"none"); }
inline void Select(int n) { std::printf(" select%d",n); }
inline void Launch() { std::printf(" launch"); }
inline void Queued() { std::printf(" queue"); }
inline void Reset() { std::printf(" reset"); }
inline void Close() { std::printf(" close"); }
inline void Difficulty() { std::printf(" difficulty"); }
inline void Show(int i) { std::printf(" show%d",i); }
inline void Logo(const char* path) { std::printf(" logo(%s)",path); }
inline void Sound(const char* value) { std::printf(" cue(%s)",value?value:"<nil>"); }
inline void State(const char* faction,const char* title,bool a,bool b,bool rings,bool skip,bool marked,
                  bool queued,bool nav,bool changed,bool session) {
    std::printf(" %s(%s) %d%d%d%d%d%d%d%d%d",faction,title,a,b,rings,skip,marked,queued,nav,changed,session);
}
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    Probe p;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        p.Test(Case{{i}});
        std::puts("");
    }
    return 0;
}
} // namespace campaignflow
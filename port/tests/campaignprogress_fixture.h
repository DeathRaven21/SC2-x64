#pragma once
#include "campaignmenu_fixture.h"
#include <vector>

namespace campaignprogress {
using campaignmenu::Check;
using campaignmenu::U;
inline constexpr const char* controls[]{
    "b_illuminate","b_cybran","campaign_uef","campaign_illuminate","campaign_cybran","progress_prev",
    "progress_sc2_ca_tut_01","progress_sc2_ca_tut_02","progress_sc2_ca_u01","progress_sc2_ca_u02",
    "progress_sc2_ca_u03","progress_sc2_ca_i01","progress_sc2_ca_i02","progress_sc2_ca_i03",
    "progress_sc2_ca_c01","progress_sc2_ca_c02","progress_sc2_ca_c03","progress_sc2_ca_tmp01"
};
inline constexpr int Count=int(sizeof(controls)/sizeof(*controls));
inline constexpr auto setup=R"(
function build(i)
    calls=''
    local key={'UEF','Illuminate','Cybran','Tutorial'}
    local campaigns={
        UEF={'SC2_CA_U01','SC2_CA_U02','SC2_CA_U03'},
        Illuminate={'SC2_CA_I01','SC2_CA_I02','SC2_CA_I03'},
        Cybran={'SC2_CA_C01','SC2_CA_C02','SC2_CA_C03'},
        Tutorial={'SC2_CA_TUT_01','SC2_CA_TUT_02'}
    }
    local campaign={}
    for k,f in ipairs(key) do
        local ops={}
        for j,code in ipairs(campaigns[f]) do
            local value=(math.floor(i/(2^j))+k)%3
            if value~=2 then ops[code]={allPrimary=value==1} end
        end
        campaign[f]=ops
    end
    campaign.UEF.SC2_CA_U06={allPrimary=i%2==1}
    if i%3==1 then campaign.Illuminate.SC2_CA_I06={allPrimary=true} end
    profile={LastCampaign=key[math.floor(i/3)%5+1],campaign=campaign}
    if i%23==3 then profile.campaign=nil end
    if i%23==7 then profile=nil end
    local f=key[math.floor(i/5)%4+1]
    if i%11==3 then campaigns[f][2]=nil end
    sequence={[f]=campaigns[f],TEMP={'SC2_CA_TMP01'}}
    if i%13==1 then sequence=campaigns end
    if i%13==2 then sequence={} end
    if i%13==3 then sequence={TEMP_TEST={'SC2_CA_TMP01'}} end
end
function import(path)
    calls=calls..' '..path
    if path=='/lua/user/prefs.lua' then return {GetCurrentProfile=function() calls=calls..' current' return profile end} end
    return {campaignSequence=sequence}
end
)";

struct Case {
    U i;
    bool Controller() const { return i&4; }
    bool Unlock() const { return i&64; }
    bool Has(int j) const { return j<6 || (i+3*j)%9; }
    int Size() const { return int(i%5); }
    std::string Script() const { return "build("+std::to_string(i)+")"; }
};

inline void Touch(const char* name,bool enabled) { std::printf(" %s=%d",name,enabled); }
inline void Mark(const char* name) { std::printf(" check(%s)",name); }
inline void Style(const char* name,const char* path) { std::printf(" %s(%s)",name,path); }
inline void Select(int index) { std::printf(" select%d",index); }
inline void Id(const char* id) { std::printf(" [%s]",id); }
template<class Probe> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):512;
    Probe p;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        p.Test(Case{U(i)});
        std::puts("");
    }
    return 0;
}
} // namespace campaignprogress
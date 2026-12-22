#pragma once
#include "summarymenu_fixture.h"
#include <string>

namespace summaryscore {
using summarymenu::U;
using summarymenu::Check;
constexpr int count=33;
inline std::string Name(int index) {
    constexpr const char* basic[]{"op_completed","op_failed","faction_movie","label_title",
        "label_difficulty","label_time","label_score","logo_faction"};
    constexpr const char* ratings[]{"rank_overall_","rating_time_","rating_combat_",
        "rating_research_","rating_obj_"};
    if (index<8) return basic[index];
    return ratings[(index-8)/5]+std::to_string((index-8)%5+1);
}

constexpr char setup[]=R"lua(
function LOC(text) trace=trace..'L';return 'loc('..text..')' end
function import(path)
    if path=='/lua/ui/campaign/campaign_info.lua' then
        trace=trace..'I'
        return {CampaignInfo=info}
    end
    if path=='/lua/user/prefs.lua' then
        trace=trace..'P'
        return {GetCurrentProfile=function() trace=trace..'G';return profile end}
    end
    assert(path=='/maps/'..name..'/'..name..'_OpStrings.lua')
    trace=trace..'M'
    if missing then return nil end
    return {OPERATION_NAME='title_'..name}
end
function Trial(i,operation,difficulty)
    name=operation
    missing=i%29==27
    trace=''
    profile={campaign={}}
    info={medals={}}
    for _,layout in ipairs({'pc','gamepad'}) do
        local icons={}
        info.medals[layout]=icons
        for level=0,4 do icons['difficulty_'..level]=layout..'_medal'..level end
        icons.off=layout..'_empty'
        icons.star_on=layout..'_on'
        icons.star_off=layout..'_off'
    end
    for j,faction in ipairs({'UEF','Cybran','Illuminate','Tutorial',''}) do
        local item={}
        for _,layout in ipairs({'pc','gamepad'}) do
            local movie='/movie/'..layout..'_'..faction
            if i%17==5 then movie='fail' end
            item[layout]={movie=movie,faction_logo=layout..'_logo_'..faction}
        end
        info[faction]=item
        local row={success=(i+j)%3==0}
        profile.campaign[faction]={[name]=row}
        local score={
            OverallMedals=(i+2*j)%9-2,
            TimeStars=(i+3*j)%9-1,
            CombatStars=(i+j)%8,
            ResearchStars=(i+j*2)%8,
            ObjectivesStars=(i+j*3)%8,
            OverallPoints=i*17-700+j*1000
        }
        if i%19==7 then score=nil end
        row[difficulty]={ScoreSummary=score}
    end
end
)lua";
struct Trial {
    U i;
    bool Pad() const { return i&1; }
    bool Loop() const { return i&2; }
    int Faction() const { return int((i/3)%4); }
    int Level() const { return int((i/5)%5); }
    int Tick() const {
        constexpr int edges[]{0,1,5,9,10,594,595,599,600,601,35994,35995,35999,36000,36001,863999};
        return i%3?edges[(i/3)%16]:int((i*197033u)%12000000);
    }
    float Fraction() const {
        constexpr float samples[]{0.f,.25f,.5f,.75f,.999998f,1.f};
        return samples[i%6];
    }
    bool Valid() const { return i%3==1; }
    bool Present(int index) const { return index<2 || (i+index*11)%23!=5; }
    std::string Operation() const {
        constexpr const char* ops[]{"SC2_TUT_01","SC2_CA_U05","sc2_tut_01","operation_with_a_very_long_name"};
        return ops[(i/11)%4];
    }
    std::string Script() const {
        return "Trial("+std::to_string(i)+",'"+Operation()+"',"+std::to_string(Level())+")";
    }
};
inline std::string Lookup(const char* group,const char* key) {
    std::printf(" %s.%s",group,key);
    return std::string("[")+key+"]";
}
inline void Objectives() { std::printf(" objs"); }
inline void Item(bool visible,const char* value) { std::printf(" %d%s",visible,value); }
template<class Driver> int Run(int argc,char** argv) {
    Driver driver;
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U j=0;j<n;++j) {
        std::printf("%u",j);
        driver.Test(Trial{j});
        std::putchar('\n');
    }
    return 0;
}
} // namespace summaryscore

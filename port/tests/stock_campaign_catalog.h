#pragma once
#include "stock_campaign_launch.h"

namespace stockcampaign {
// Follow the shipped campaign sequence with a private in-memory profile.
// Verify the actual menu, return to a clean profile, then start Prime Target.
inline void CheckCatalog(LaunchHost& host) {
    auto& catalog=host.catalog;
    catalog.Initialize();
    Require(catalog.operationsPerFaction==6,"campaign catalog");
    catalog.Activate(true);
    Require(catalog.menu && catalog.menu->visible,"campaign menu");
    auto& scene=*catalog.menu;
    auto condition=[&](const std::string& name,bool wanted) {
        auto* element=scene.Find(name.c_str());
        if (!element || element->enabled!=wanted)
            throw std::runtime_error(name+(element?" in wrong state":" missing"));
    };
    auto state=[&](int wins) {
        lua_pushinteger(host.L,wins);
        lua_setglobal(host.L,"achieved");
        host.Script(R"lua(
            local sequence=import('/lua/ui/campaign/campaignmanager.lua').campaignSequence
            local passed={}
            local n=0
            for _,faction in ipairs({'UEF','Illuminate','Cybran'}) do
                passed[faction]={}
                for _,op in ipairs(sequence[faction]) do
                    n=n+1
                    if n<=achieved then passed[faction][op]={allPrimary=true} end
                end
            end
            assert(n==18)
            achieved=nil
            import('/lua/user/prefs.lua').SetToCurrentProfile('campaign',passed)
        )lua");
        catalog.RefreshFactions();
        catalog.RefreshProgress();
    };
    auto check=[&](int wins) {
        std::printf("Unlocked after %d wins\n",wins);
        condition("campaign_uef",true);
        condition("campaign_illuminate",wins>=6);
        condition("campaign_cybran",wins>=12);
        condition("campaign_tutorial",true);
        condition("progress_sc2_ca_tut_01",true);
        condition("progress_sc2_ca_tut_02",true);
        for (int i=0;i<18;++i) {
            auto name=std::string("progress_sc2_ca_")+"uic"[i/6]+"0"+std::to_string(1+i%6);
            condition(name,i<=wins);
        }
    };
    check(0);
    Require(catalog.difficulty==2,"default difficulty");
    for (int expected:{3,1,2}) {
        host.Click(scene,"CampaignToggleDifficulty");
        Require(catalog.difficulty==expected,"difficulty did not cycle");
        std::printf("Difficulty %d\n",expected);
    }
    for (int n=1;n<=18;++n) {
        state(n);
        check(n);
    }
    int index=0;
    for (const char* faction:{"UEF","Illuminate","Cybran","Tutorial"}) {
        host.Click(scene,"SelectFaction",faction);
        Require(catalog.faction==faction,"faction selection");
        for (int i=0;i<(index==3?2:6);++i) {
            catalog.SelectOperation(i);
            auto id=std::string("SC2_CA_")+(index==3?"TUT_":std::string(1,"UIC"[index]))+"0"+std::to_string(1+i);
            auto* title=scene.Find("t_op_title");
            Require(catalog.operation==id && title && !title->style.text.empty(),"operation title");
            std::printf("Catalog selected %s\n",id.c_str());
        }
        ++index;
    }
    state(0);
    check(0);
    host.Click(scene,"SelectFaction","UEF");
    catalog.SelectOperation(0);
    Require(catalog.operation=="SC2_CA_U01","return to first operation");
    if (!catalog.skipNIS) host.Click(scene,"SkipNisToggle");
    host.Click(scene,"StartSelectedCampaignOp");
}
} // namespace stockcampaign

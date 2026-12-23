#pragma once
#include "stock_campaign_native.h"
#include "stock_skirmish_native.h"

namespace stockcampaign {
// A campaign request carries its own mod table. Validate the selected
// entry, the active entry and the resulting transport capacity separately.
// The base commander takes fifteen storage slots, the campaign version one.
inline void CheckCampaignRules(const char* mission,const LaunchInfoBase& launch,
                               RRuleGameRules& rules,lua_State* L) {
    auto branch=[](const LuaObject& mods) {
        auto* state=mods.State();
        const auto top=lua_gettop(state);
        std::string result;
        if (mods.Push() && lua_istable(state,-1) && lua_objlen(state,-1)==1) {
            lua_rawgeti(state,-1,1);
            if (lua_istable(state,-1)) {
                lua_pushliteral(state,"uid");
                lua_rawget(state,-2);
                if (auto* id=lua_tostring(state,-1)) result=id;
            }
        }
        lua_settop(state,top);
        return result;
    };
    auto selected=branch(LuaDecode(launch.mScenarioMods,L));
    lua_getglobal(L,"__active_mods");
    auto active=branch(LuaObject(L,-1));
    lua_pop(L,1);
    Require(selected=="6AAFE20A-E851-11DB-B8BE-ECC755D89593" && selected==active,
            "campaign branch selection");
    for (auto name:{"uul0001","uil0001","ucl0001"}) {
        auto* bp=rules.FindUnit(RResId(name));
        Require(bp && bp->mTransport.mStorageSize==1,
                "campaign commander transport values");
    }
    auto* carrier=rules.FindUnit(RResId("uua0901"));
    Require(carrier && carrier->mTransport.mStorageSlots==15,"campaign transport slots");
    std::printf("campaign rules %s selected %s active %s commander size 1 transport slots 15\n",
                mission,selected.c_str(),active.c_str());
}

inline void CheckCampaignResearch(lua_State* sim,lua_State* user) {
    stockskirmish::Script(sim,R"lua(
        local projects=import('/lua/sim/Research.lua').ResearchDefinitions
        assert(projects.CBA_MASSCONVERSION and not projects.CBU_MASSCONVERTOR)
    )lua");
    stockskirmish::Script(user,R"lua(
        assert(__active_mods and table.getn(__active_mods)==1)
        assert(__active_mods[1].uid=='6AAFE20A-E851-11DB-B8BE-ECC755D89593')
        assert(type(__blueprints)=='table' and categories and categories.COMMAND)
        local layout=import('/lua/ui/game/research/research_layout.lua').research_layout
        local tab=layout.CYBRAN_STRUCTURES
        local node=tab.CBA_MASSCONVERSION
        assert(node and node.col==5 and node.row==6 and not tab.CBU_MASSCONVERTOR)
    )lua");
    std::puts("campaign research CBA_MASSCONVERSION column 5 row 6");
}

// WldSession::Preload loads rules using the selected launch's encoded
// mod table. This CPU path also starts the frontend before creating the
// catalog. The UI, simulation and rule states must see the same set.
template<class Play>
int RunHosted(const char* gameData,const Mission& mission,bool skip,unsigned previous,
              void (*start)(LaunchHost&),Play play) {
    std::unique_ptr<LaunchHost> host;
    std::unique_ptr<SessionLaunch> pending;
    auto select=[&] {
        for (const auto* archive:{"projectiles.scd","effects.scd"}) {
            auto path=std::string(gameData)+"/"+archive;
            DISK_GetFileSystem()->AddSearchPath(path.c_str(),"/",false);
        }
        host=std::make_unique<LaunchHost>();
        pending=host->Start(mission,skip,previous,start);
        return pending->mInfo->mScenarioMods;
    };
    return stockskirmish::Run(true,{},gameData,nullptr,nullptr,false,nullptr,{},
        [&](RRuleGameRulesImpl& rules,CDiskWatchHost& watch) {
            auto context=std::move(host);
            auto launch=std::move(pending);
            CheckCampaignRules(mission.id,*launch->mInfo,rules,rules.State());
            play(*context,*launch,rules,watch);
            return 0;
        },{},{},select);
}
} // namespace stockcampaign

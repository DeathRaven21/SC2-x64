#pragma once
#include "stock_world_input.h"
#include "../src/moho/SimulationTime.h"
#include "../src/moho/LuaTable.h"
#include "../src/moho/ResearchView.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserResearch.h"
#include <cstdio>
#include <cstring>

namespace stockdlc {
using stockskirmish::Require;

// Inspect an already launched stock skirmish. The expected value comes
// from the test case, independently of the player's current preferences.
inline bool OfficialMod(lua_State* L) {
    const int top=lua_gettop(L);
    lua_getglobal(L,"__active_mods");
    const bool table=lua_istable(L,-1);
    bool official=false;
    if (table) {
        for (std::size_t i=1;i<=lua_objlen(L,-1);++i) {
            lua_rawgeti(L,-1,int(i));
            if (lua_istable(L,-1)) {
                lua_getfield(L,-1,"location");
                auto* path=lua_tostring(L,-1);
                if (path && !_stricmp(path,"/mods/dlc1")) official=true;
                lua_pop(L,1);
            }
            lua_pop(L,1);
        }
    }
    lua_settop(L,top);
    Require(table,"Missing session mod table");
    return official;
}

inline void CheckWorld(stockworld::Session& s,bool enabled) {
    using namespace Moho;
    Require(OfficialMod(s.sim.mLua)==enabled,"DLC simulation mod selection");
    Require(OfficialMod(s.L)==enabled,"DLC user mod selection");
    const auto index=s.view.army;
    auto* published=s.receiver.Player().Army(index);
    Require(published && index<s.sim.mArmies.size() && s.sim.mArmies[index],"DLC focus army");
    auto& army=*s.sim.mArmies[index];
    auto defs=ResearchPanel::ReadScript(s.L,"/lua/sim/Research.lua","ResearchDefinitions");
    auto layout=ResearchPanel::ReadScript(s.L,"/lua/ui/game/research/research_layout.lua","research_layout");
    const unsigned total=enabled?324u:296u;
    Require(army.mResearch.size()==total && published->mResearch.size()==total &&
            LuaTableCount(defs)==total,"DLC research definition counts");
    for (const auto& [id,def]:army.mResearch) {
        auto* item=published->FindResearch(id);
        Require(item && item->name==def.mName && LuaIsTable(LuaRawField(defs,def.mName.c_str())),
                "Research definitions disagree between the simulation and UI");
    }
    // The fourteen units in the stock NO_DLC restriction and their tree entries.
    struct Entry { const char* unit;const char* group;const char* tech; };
    static constexpr Entry entries[]={
        {"uul0003d1","UEF_LAND","ULU_COMBATENGINEER"},
        {"uub0705d1","UEF_STRUCTURES","UBU_RESEARCHCONVERTOR"},
        {"uux0105d1","UEF_NAVAL","USU_MEGABATTLESHIP"},
        {"uux0113d1","UEF_LAND","ULU_BASEASSAULT"},
        {"uux0116d1","UEF_STRUCTURES","UBU_EXPSHIELD"},
        {"uca0105d1","CYBRAN_AIR","CAU_SCOUT"},
        {"ucb0205d1","CYBRAN_STRUCTURES","CBU_NUKEREDIRECTOR"},
        {"ucb0401d1","CYBRAN_STRUCTURES","CBU_MASSRECLAIMER"},
        {"ucx0104d1","CYBRAN_LAND","CLU_STEALTH_D1"},
        {"ucx0117d1","CYBRAN_LAND","CLU_MONKEYLORD"},
        {"uil0106d1","ILLUMINATE_LAND","ILU_SNIPER"},
        {"uix0104d1","ILLUMINATE_STRUCTURES","IBU_SHIELDSMASHER"},
        {"uix0105d1","ILLUMINATE_AIR","IAU_MEGAGUNSHIP"},
        {"uix0118d1","ILLUMINATE_STRUCTURES","IBU_RADAR"}
    };
    for (const auto& e:entries) {
        auto* unit=s.orders.rules->FindUnit(RResId(e.unit));
        Require(bool(unit)==enabled,e.unit);
        auto group=LuaRawField(layout,e.group);
        Require((army.ResearchId(e.tech)!=~0u)==enabled &&
                LuaIsTable(LuaRawField(group,e.tech))==enabled,e.tech);
    }
    std::printf("DLC world %d research %u optional units %u\n",int(enabled),total,enabled?14u:0u);
}

// Use a normal skirmish with research on and no unit exclusions. Open the
// local army's Land tab (Air for Cybran). A second check after a purchase
// waits for the caller to publish the confirmed command and build mask.
inline void CheckTree(stockworld::Session& s,const Moho::ui::ResearchView& tree,
                      bool enabled,bool purchased=false) {
    using namespace Moho;
    struct Sample {
        const char *tab,*tech,*unit,*factory;
        unsigned baseNodes,dlcNodes;
    };
    static constexpr Sample cases[]={
        {"LAND","ULU_COMBATENGINEER","uul0003d1","uub0001",24,27},
        {"AIR","CAU_SCOUT","uca0105d1","ucb0002",17,19},
        {"LAND","ILU_SNIPER","uil0106d1","uib0001",26,28}
    };
    auto index=s.view.army;
    auto* shown=s.receiver.Player().Army(index);
    Require(shown && index<s.sim.mArmies.size() && s.sim.mArmies[index],"DLC research focus");
    auto& army=*s.sim.mArmies[index];
    const auto faction=unsigned(shown->mVariable.mFaction);
    Require(faction<3 && (!purchased || enabled),"DLC research case");
    const auto& e=cases[faction];
    Require(tree.Open() && tree.Group()==e.tab &&
            tree.Nodes()==(enabled?e.dlcNodes:e.baseNodes),"DLC research tab");
    auto* button=tree.Find(e.tech);
    auto* icon=tree.Find((std::string("icon_")+e.tech).c_str());
    Require(bool(button)==enabled && bool(icon)==enabled,e.tech);
    if (!enabled) return;
    const auto id=army.ResearchId(e.tech);
    auto* entry=shown->FindResearch(id);
    Require(entry && entry->name==e.tech && button->userData==int(id) &&
            button->enabled && !button->skipHit && icon->visible,"DLC research control");
    Require(army.ResearchFlag(id,2)==purchased && bool(entry->completed)==purchased,
            "DLC research completion");
    auto* unit=s.orders.rules->FindUnit(RResId(e.unit));
    auto* factory=s.orders.rules->FindUnit(RResId(e.factory));
    Require(unit && factory && factory->mEconomy.mBuildable.mSet.Contains(unsigned(unit->mBlueprintOrdinal)),
            "DLC factory category");
    const auto ordinal=unsigned(unit->mBlueprintOrdinal);
    Require(army.mVariable.mCategories[1].mSet.Contains(ordinal)==purchased &&
            shown->mVariable.mCategories[1].mSet.Contains(ordinal)==purchased,
            "DLC build permission");
    std::printf("DLC research %s factory %s unit %s confirmed %d\n",
                e.tech,e.factory,e.unit,int(purchased));
}

// Exercise the research tab reached through the player, including the
// first newly buildable unit. Only wait for points earned in the match.
template<class Player>
void Exercise(Player& p,bool enabled,bool purchase) {
    auto& s=p.s;
    int faction=s.receiver.Player().Army(s.view.army)->mVariable.mFaction;
    auto& tree=*p.panels.research;
    p.Key(VK_TAB);
    p.PanelClick(faction==1?"rb_air":"rb_land");
    CheckTree(s,tree,enabled);
    if (purchase) {
        const int costs[]={7,8,5};
        auto step=[&] {p.Update(.1/Moho::GameSpeedMultiplier(s.client.clients.GameSpeed()));};
        for (int i=0;tree.Available()<costs[faction] && i<3000 && !s.sim.mStopped;++i) {
            step();
            if (i%50==49) p.Render(true);
        }
        std::printf("DLC earned research %d of %d at tick %d\n",tree.Available(),costs[faction],s.sim.mTick);
        Require(tree.Available()>=costs[faction],"Insufficient earned research");
        auto buy=[&](const char* key) {
            p.PanelClick(key);
            Require(tree.LastPurchase(),key);
        };
        if (faction==0) {
            buy("ULB_REGENERATION");buy("ULB_HEALTH");buy("ULU_COMBATENGINEER");
        } else if (faction==1) {
            buy("CAB_REGENERATION");buy("CAB_RADAR");buy("CAB_VISION");buy("CAU_SCOUT");
        } else {
            buy("ILB_BUILDCOST");buy("ILB_BUILDTIME");buy("ILU_SNIPER");
        }
        for (int i=0;i<24;++i) step();
        p.CapturePanel(".dlc-unlocked.png");
        CheckTree(s,tree,true,true);
    }
    p.Key(VK_TAB);
}
} // namespace stockdlc

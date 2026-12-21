#include "AiBrainLuaInternal.h"
#include "LuaTable.h"
#include "ResearchQueue.h"
#include "Unit.h"
#include "gpg/Str.h"

namespace Moho::ai_lua {
namespace {
int StartResearch(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {              // 0x64b780
    auto& army=Army(brain);
    const unsigned id=army.ResearchId(String(L,2));
    const int boost=lua_gettop(L)>=3 ? LuaArgument(L,3).ToInteger():1;
    const bool clear=lua_gettop(L)>=4 && LuaArgument(L,4).ToBoolean();
    SResearchCommand order(id,unsigned(boost));
    order.mUnknown04=int(army.mConstant.mIndex);
    RESEARCH_IssueCommand(*army.GetSim(),order,clear);
    return 0;
}

unsigned Resolve(SimArmy& army,const LuaObject& name) {
    auto* text=name.PushArgument().ToString();
    unsigned id=text ? army.ResearchId(text):~0u;
    lua_pop(name.State(),1);
    return id;
}

int CompleteResearch(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {            // 0x64b9c0
    auto& army=Army(brain);
    for (LuaTableIterator it(LuaObject(L,2));it;++it)
        army.CompleteResearch(Resolve(army,it.Value()),brain);
    return 1; // The original leaves the last argument as its return value.
}

int ResearchRestrict(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {            // 0x64bd40
    bool enabled=LuaArgument(L,3).ToBoolean();
    auto& army=Army(brain);
    for (LuaTableIterator it(LuaObject(L,2));it;++it) {
        auto id=Resolve(army,it.Value());
        if (id!=~0u) army.SetResearchFlag(id,4,enabled,1);
    }
    return 1;
}

int ApplyAllResearchToUnit(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {     // 0x64c000
    Army(brain).ApplyAllResearchToUnit(Unit::Require(L,2));
    return 1;
}

int HasResearched(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {              // 0x64c1c0
    auto& army=Army(brain);
    std::string text=gpg::STR_Trim(String(L,2));
    std::vector<std::string> names;
    if (!text.empty()) gpg::STR_GetTokens(text.c_str(),",",&names);
    for (const auto& name:names) {
        if (!army.HasResearchedTechnology(name)) {
            lua_pushboolean(L,0);
            return 1;
        }
    }
    lua_pushboolean(L,1);
    return 1;
}
} // namespace

const LuaBinding researchMethods[] {
    {"StartResearch","StartResearch(army, researchName, [boostLevel], [clear])",Method<StartResearch>},
    {"CompleteResearch","CAiBrain:CompleteResearch(researchTech)",Method<CompleteResearch>},
    {"ResearchRestrict","CAiBrain:ResearchRestrict( researchTech, enable )",Method<ResearchRestrict>},
    {"ApplyAllResearchToUnit","CAiBrain:ApplyResearchToUnit(unit)",Method<ApplyAllResearchToUnit>},
    {"HasResearched","CAiBrain:HasResearched(researchTech)",Method<HasResearched>}
};
} // namespace Moho::ai_lua

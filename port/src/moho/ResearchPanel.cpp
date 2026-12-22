#include "ResearchPanel.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"
#include "UserResearch.h"
#include <cmath>
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};
std::string Text(const LuaObject& object) {
    if (!object.Push()) return {};
    auto* L=object.State();
    auto* s=lua_tostring(L,-1);
    std::string value=s?s:"";
    lua_pop(L,1);
    return value;
}
std::string Text(const LuaObject& object,const char* field) {
    return Text(LuaRawField(object,field));
}
int Number(const LuaObject& object) {
    if (!object.Push()) return 0;
    auto* L=object.State();
    int value=int(lua_tointeger(L,-1));
    lua_pop(L,1);
    return value;
}
int Number(const LuaObject& object,const char* field) {
    return Number(LuaRawField(object,field));
}
std::map<std::string,std::string> Pairs(const LuaObject& object) {
    std::map<std::string,std::string> result;
    if (LuaIsTable(object)) for (LuaTableIterator it(object);it;++it)
        result.emplace(Text(it.Key()),Text(it.Value()));
    return result;
}
std::vector<std::string> Prerequisites(const std::string& s) {
    std::vector<std::string> result;
    auto trimmed=gpg::STR_Trim(s.c_str());
    if (!trimmed.empty()) gpg::STR_GetTokens(trimmed.c_str(),",",&result);
    return result;
}
} // namespace

LuaObject ResearchPanel::ReadScript(lua_State* L,const char* path,const char* field) {
    Stack stack{L};
    lua_newtable(L);
    lua_getglobal(L,"doscript");
    lua_pushstring(L,path);
    lua_pushvalue(L,-3);
    if (lua_pcall(L,2,0,0)) {
        auto* reason=lua_tostring(L,-1);
        throw LuaRuntimeError(reason?reason:path);
    }
    lua_getfield(L,-1,field);
    if (!lua_istable(L,-1)) throw LuaRuntimeError(path);
    return {L,-1};
}

void ResearchPanel::Load() {
    auto definitions=ReadScript(mState,"/lua/sim/Research.lua","ResearchDefinitions");
    auto layout=ReadScript(mState,"/lua/ui/game/research/research_layout.lua","research_layout");
    auto grid=ReadScript(mState,"/lua/ui/game/research/research_grid.lua","research_grid");
    Load(definitions,layout,grid);
}

ResearchPanel::GridData ResearchPanel::ReadGrid(const LuaObject& grid,bool controller) {
    auto style=LuaRawField(grid,controller?"x360_researchtree":"pc_researchtree");
    if (!LuaIsTable(style)) throw LuaRuntimeError(controller?"Missing controller research grid":
                                                          "Missing PC research grid");
    GridData data;
    data.unitWidth=Number(style,"grid_unit_width");
    data.unitHeight=Number(style,"grid_unit_height");
    data.elementWidth=Number(style,"element_width");
    data.elementHeight=Number(style,"element_height");
    data.iconWidth=Number(style,"icon_width");
    data.iconHeight=Number(style,"icon_height");
    data.levelX=Number(grid,"level_label_x_offset");
    data.levelY=Number(grid,"level_label_y_offset");
    data.levelFont=Text(grid,"level_label_font");
    data.lineHeight=Number(grid,"grid_line_height");
    data.lineActive=Text(grid,"grid_line_texture_active");
    data.lineInactive=Text(grid,"grid_line_texture_inactive");
    data.initial=Pairs(LuaRawField(grid,"initial_research"));
    data.sounds=Pairs(LuaRawField(grid,"sounds"));
    data.colors=Pairs(LuaRawField(grid,"state_colors"));
    auto images=LuaRawField(grid,"button_images");
    if (LuaIsTable(images)) data.images=Pairs(LuaRawField(images,controller?"x360":"pc"));
    return data;
}

void ResearchPanel::Load(const LuaObject& definitions,const LuaObject& layout,const LuaObject& grid) {
    if (!LuaIsTable(definitions) || !LuaIsTable(layout) || !LuaIsTable(grid))
        throw LuaRuntimeError("Expected research definitions, layout and grid");
    LoadLayout(definitions,layout,ReadGrid(grid,false),{});
}

void ResearchPanel::LoadLayout(const LuaObject& definitions,const LuaObject& layout,GridData data,
                               const std::string& localizedIcon) {
    std::map<std::string,Definition> catalog;
    for (LuaTableIterator it(definitions);it;++it) {
        const auto& value=it.Value();
        Definition def;
        def.label=Text(value,"NAME");
        def.info=Text(value,"INFO");
        def.affects=Text(value,"tip_affects");
        def.type=Text(value,"tip_type");
        def.cost=Number(value,"COST");
        auto usage=LuaRawField(value,"tip_usage_cost");
        if (!LuaIsNil(usage)) def.usageCost=Number(usage);
        auto unlock=LuaRawField(value,"BuildRestrictionRemoval");
        if (LuaIsTable(unlock)) {
            for (LuaTableIterator item(unlock);item;++item) {
                if (Number(item.Key())==1) {
                    def.unlockCategory=Text(item.Value());
                    break;
                }
            }
        }
        def.prerequisites=Prerequisites(Text(value,"PREREQUISITES"));
        auto boosts=LuaRawField(value,"BOOSTS");
        def.hasBoosts=LuaIsTable(boosts);
        if (def.hasBoosts) for (LuaTableIterator level(boosts);level;++level)
            def.boosts.emplace(Number(level.Key()),Number(level.Value(),"COST"));
        catalog.emplace(Text(it.Key()),std::move(def));
    }
    std::map<std::string,std::vector<Node>> groups;
    for (LuaTableIterator tab(layout);tab;++tab) {
        auto& entries=groups[Text(tab.Key())];
        for (LuaTableIterator it(tab.Value());it;++it) {
            auto key=Text(it.Key());
            auto def=catalog.find(key);
            if (def==catalog.end()) continue;
            auto& node=entries.emplace_back();
            node.tech=std::move(key);
            auto icon=localizedIcon.empty()?LuaObject{}:LuaRawField(it.Value(),localizedIcon.c_str());
            node.icon=icon.State() && !LuaIsNil(icon)?Text(icon):Text(it.Value(),"icon");
            node.column=Number(it.Value(),"col");
            node.row=Number(it.Value(),"row");
            node.label=def->second.label;
            node.info=def->second.info;
            node.type=def->second.type;
            node.affects=def->second.affects;
            // The UI keeps spaces in comma-separated control names (0xbfd9c0,
            // 0xbff40d). Only the unlock predicate trims the complete field.
            auto raw=Text(LuaRawField(definitions,node.tech.c_str()),"PREREQUISITES");
            if (!raw.empty()) gpg::STR_GetTokens(raw.c_str(),",",&node.prerequisites);
        }
    }
    mGrid=std::move(data);
    mDefinitions=std::move(catalog);
    mGroups=std::move(groups);
    mFocus=nullptr;
    Refresh();
}

void ResearchPanel::Refresh() {
    // Predicted charges already reduced the displayed balance. Do not
    // replace it from the published economy until all charges have cleared.
    auto* army=Focus();
    if (!army) {
        mBalance=0;
    } else if (army!=mFocus || !army->mResearchSpent) {
        float points=army->mVariable.mEconomy.mValues[0].mResearch;
        mBalance=int(std::floor(points))-int(army->mResearchSpent);
    }
    mFocus=army;
}

const ResearchPanel::Definition* ResearchPanel::Lookup(const UserResearchState* state) const {
    if (!state) return nullptr;
    auto it=mDefinitions.find(state->name);
    return it==mDefinitions.end()?nullptr:&it->second;
}

int ResearchPanel::Cost(unsigned id) const {
    auto* army=Focus();
    auto* state=army?army->FindResearch(id):nullptr;
    auto* def=Lookup(state);
    if (!def) return 0;
    if (!state->count) return def->cost;
    auto level=def->boosts.find(state->count);
    return level==def->boosts.end()?0:level->second;
}

int ResearchPanel::UsageCost(const std::string& tech) const {
    auto item=mDefinitions.find(tech);
    return item==mDefinitions.end()?-1:item->second.usageCost;
}

std::string ResearchPanel::UnlockCategory(const std::string& tech) const {
    auto item=mDefinitions.find(tech);
    return item==mDefinitions.end()?std::string():item->second.unlockCategory;
}

const RUnitBlueprint* ResearchPanel::UnlockUnit(const std::string& tech) const {
    auto category=UnlockCategory(tech);
    auto* rules=mOrders.rules;
    if (!rules || category.empty()) return nullptr;
    if (auto* unit=rules->FindUnit(RResId(category.c_str()))) return unit;
    auto* units=rules->Units();
    if (!units) return nullptr;
    const auto& set=rules->LookupCategory(category.c_str()).mSet;
    const RUnitBlueprint* result=nullptr;
    for (auto& entry:*units) {
        auto* unit=entry.second;
        if (unit && set.Contains(unsigned(unit->mBlueprintOrdinal))) {
            // A broad category cannot supply one unit's construction values.
            if (result && result!=unit) return nullptr;
            result=unit;
        }
    }
    return result;
}

bool ResearchPanel::Unlocked(unsigned id) const {
    auto* army=Focus();
    auto* def=Lookup(army?army->FindResearch(id):nullptr);
    if (!def) return false;
    // The original accepts any one prerequisite, including research queued
    // locally whose confirmation has not reached the next published frame.
    for (auto& key:def->prerequisites) {
        auto* parent=army->FindResearch(Id(key));
        if (parent && ((parent->flags&2) || parent->count)) return true;
    }
    return def->prerequisites.empty();
}

bool ResearchPanel::CanBuy(const UserResearchState& state,const Definition& def) const {
    if (!def.hasBoosts && (state.count || (state.flags&2))) return false;
    return !state.count || def.boosts.count(state.count);
}

bool ResearchPanel::TryResearch(const std::string& key) {
    auto* army=Focus();
    auto id=Id(key);
    auto* state=army?army->FindResearch(id):nullptr;
    return state && state->name==key && TryResearch(id);
}
bool ResearchPanel::TryResearch(unsigned id) {
    Refresh();
    auto* army=Focus();
    auto* state=army?army->FindResearch(id):nullptr;
    auto* def=Lookup(state);
    if (!def || !Unlocked(id) || !CanBuy(*state,*def)) return false;
    int cost=Cost(id);
    if (cost>mBalance) return false;
    mBalance-=cost;
    auto level=state->count;
    state->flags|=8;
    ++state->count;
    army->mResearchSpent+=unsigned(cost);
    if (level>state->costs.size()) state->costs.resize(level);
    state->costs.insert(state->costs.begin()+level,unsigned(cost));
    mOrders.player->IssueResearch(mOrders.driver,mOrders.view.army,SResearchCommand(id,level),false);
    return true;
}

const char* ResearchPanel::Node::ImageKey(bool down) const {
    switch (state) {
    case State::Researched: return down?"down_researched":"up_researched";
    case State::Available: return down?"down_unresearched":"up_unresearched";
    case State::Unavailable: return down?"down_unavailable":"up_unavailable";
    case State::Locked: return down?"down_locked":"up_locked";
    default: return "disabled";
    }
}

int ResearchPanel::Node::Left(const GridData& grid,int origin) const {
    return int(float(origin+(column-1)*grid.unitWidth)+0.5f*float(grid.unitWidth-grid.elementWidth));
}
int ResearchPanel::Node::Top(const GridData& grid,int origin) const {
    return int(float(origin+(row-1)*grid.unitHeight)+0.5f*float(grid.unitHeight-grid.elementHeight));
}

std::vector<ResearchPanel::Node> ResearchPanel::Nodes(const std::string& group) const {
    auto* army=Focus();
    auto tab=mGroups.find(group);
    if (!army || tab==mGroups.end()) return {};
    auto result=tab->second;
    for (auto& node:result) {
        node.id=Id(node.tech);
        auto* state=army->FindResearch(node.id);
        if (!state || state->name!=node.tech) continue;
        node.level=state->count;
        node.completed=state->completed;
        node.flags=state->flags;
        node.cost=Cost(node.id);
        bool unlocked=Unlocked(node.id);
        node.canBuy=!(state->flags&4) && unlocked && node.cost<=mBalance &&
                    CanBuy(*state,mDefinitions.at(node.tech));
        if ((state->flags&3) || state->count) node.state=State::Researched;
        else if (state->flags&4) node.state=State::Disabled;
        else if (!unlocked) node.state=State::Locked;
        else if (node.cost>mBalance) node.state=State::Unavailable;
        else node.state=State::Available;
    }
    return result;
}
} // namespace Moho

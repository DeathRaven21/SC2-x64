#include "SimArmy.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "EntityScript.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
LuaObject ResearchTable(Sim& sim) {
    auto* L=sim.mLua;
    if (!L) return {};
    auto module=LuaImport(L,"/lua/sim/Research.lua");
    if (!module.Push()) return {};
    LuaObject table=LuaRawField(LuaObject(L,-1),"ResearchDefinitions");
    lua_pop(L,1);
    return table;
}

namespace {
std::string Name(const LuaObject& value) {
    auto* text=value.PushArgument().ToString();
    std::string name=text ? text:"";
    lua_pop(value.State(),1);
    return name;
}
} // namespace

void ReadResearchDefinitions(ResearchDefinitions& out,RRuleGameRules& rules,
                             const LuaObject& table) {                       // 0x80d130..0x80d7fa
    if (!LuaIsTable(table)) return;
    for (LuaTableIterator it(table);it;++it) {
        ResearchDef def(Name(it.Key()));
        auto add=[&](const LuaObject& entry,unsigned key) {
            auto cats=LuaRawField(entry,"CATS");
            if (cats.State() && !LuaIsNil(cats))
                def.mModifiers.emplace(key,rules.ParseCategory(Name(cats).c_str()));
        };
        auto list=LuaRawField(it.Value(),"Modifiers");
        if (LuaIsTable(list)) {
            for (LuaTableIterator mod(list);mod;++mod) {
                unsigned key=unsigned(mod.Key().PushArgument().ToInteger());
                lua_pop(mod.Key().State(),1);
                add(mod.Value(),key);
            }
        } else add(it.Value(),0);
        out.emplace(unsigned(out.size()),std::move(def));
    }
}

void SimArmy::LoadResearchDefinitions() {
    auto* sim=GetSim();
    if (sim && sim->mRules) ReadResearchDefinitions(mResearch,*sim->mRules,ResearchTable(*sim));
}

ResearchDef* SimArmy::FindResearch(unsigned id) {
    auto it=mResearch.find(id);
    return it==mResearch.end() ? nullptr:&it->second;
}

unsigned SimArmy::ResearchId(const std::string& name) const {
    for (auto& [id,def]:mResearch)
        if (def.mName==name) return id;
    return ~0u;
}

bool SimArmy::ResearchFlag(unsigned id,unsigned mask) const {
    auto it=mResearch.find(id);
    return it!=mResearch.end() && (it->second.mFlags&mask)!=0;
}

void SimArmy::SetResearchFlag(unsigned id,unsigned mask,bool enable,unsigned value) {
    if (auto* def=FindResearch(id)) {
        if (enable) def->mFlags|=mask;
        else def->mFlags&=~mask;
        mResearchSync[id]={def->mFlags,value};
    }
}

bool SimArmy::HasResearchedTechnology(const std::string& name) const {
    unsigned id=ResearchId(name);
    if (id!=~0u) return ResearchFlag(id,2);
    gpg::LOG_Printf("HasResearchedTechnology: Unable to find research: %s. It may not exist.",
                    name.c_str());
    return false;
}

void SimArmy::SyncResearch() const {
    auto* sim=GetSim();
    for (const auto& entry:mResearch)
        sim->mSync.Update(&entry.second.mFlags,4);
}

void SimArmy::ApplyResearch(const std::string& name,const EntityCategory& category,
                            unsigned level,unsigned modifier) const {
    auto units=CollectUnits(category);
    for (auto* member:units.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (unit && !unit->IsDead() && !unit->IsDestroyed() && !unit->IsBeingBuilt())
            CallEntityMethod(*unit,"OnResearchedTechnologyAdded",name.c_str(),int(level),int(modifier));
    }
}

void SimArmy::ApplyAllResearchToUnit(Unit* unit) const {
    if (!unit) return;
    auto* bp=unit->GetUnitBlueprint();
    for (auto& [id,item]:mResearch) {
        if (!ResearchFlag(id,2)) continue;
        // The original copies the definition before invoking any Lua code.
        ResearchDef def=item;
        for (const auto& [modifier,category]:def.mModifiers) {
            if (!bp || !category.mHelper.mRules ||
                !category.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) continue;
            for (unsigned i=0;i<def.mLevel;++i)
                CallEntityMethod(*unit,"OnResearchedTechnologyAdded",def.mName.c_str(),
                                 int(i+1),int(modifier));
        }
    }
}

void SimArmy::FinishResearch(unsigned id,CAiBrain* brain) {
    SetResearchFlag(id,2,true,1);
    auto& def=*FindResearch(id);
    ++def.mLevel;
    for (auto& [modifier,category]:def.mModifiers)
        ApplyResearch(def.mName,category,def.mLevel,modifier);
    if (brain) CallEntityMethod(*brain,"OnResearchTechnology",def.mName.c_str(),"complete");
}

void SimArmy::CompleteResearch(unsigned id,CAiBrain& brain) {
    if (id==~0u || !FindResearch(id) || ResearchFlag(id,2)) return;
    if (auto* stats=GetStats()) stats->Add("Economy_Research_Learned_Count",1);
    FinishResearch(id,&brain);
}

void SimArmy::UnlockAllResearch() {
    for (auto& [id,def]:mResearch)
        if (!(def.mFlags&2)) FinishResearch(id,GetBrain());
}

void SimArmy::UnlockAllUnitsNoResearch() {
    auto table=ResearchTable(*GetSim());
    for (auto& [id,def]:mResearch) {
        auto item=LuaRawField(table,def.mName.c_str());
        auto removal=LuaRawField(item,"BuildRestrictionRemoval");
        if (removal.State() && !LuaIsNil(removal) && !(def.mFlags&2))
            FinishResearch(id,GetBrain());
        else SetResearchFlag(id,4,true,1);
    }
}
} // namespace Moho

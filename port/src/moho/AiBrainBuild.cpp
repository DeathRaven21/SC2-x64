#include "AiBrainLuaInternal.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "CategoryLua.h"
#include "GameRules.h"
#include "LuaVectors.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <cmath>
#include <cstring>

namespace Moho {
Unit* Unit::FromRef(gpg::RRef ref) {
    return static_cast<Unit*>(gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<Unit>()).mObj);
}

Unit* Unit::Require(lua_State* L,int index) {
    auto* unit=RequireLiveOrExpired(L,index);
    if (!unit) throw LuaRuntimeError("Game object has been destroyed");
    return unit;
}

Unit* Unit::RequireLiveOrExpired(lua_State* L,int index) {
    bool found=false;
    auto* object=CScriptObject::Find(L,index,&found);
    // The binding translates these failures into Lua errors after releasing
    // any native temporaries belonging to the caller.
    if (!found) throw LuaRuntimeError("Expected a game object. (Did you call with '.' instead of ':'?)");
    if (!object) return nullptr;
    auto* unit=FromRef(gpg::REF_MakeDynamic(object));
    if (!unit) throw LuaRuntimeError("Incorrect type of game object.  (Did you call with '.' instead of ':'?)");
    return unit;
}

bool Unit::CanBuild(const RUnitBlueprint& target) const {
    auto* bp=GetUnitBlueprint();
    if (!mArmy || !bp) return false;
    auto available=mArmy->mVariable.mCategories[1]*bp->mEconomy.mBuildable;
    return (available-GetAttributes().mCategory).mSet.Contains(unsigned(target.mBlueprintOrdinal));
}

bool CAiBrain::CanBuild(const Unit& unit,const char* name) const {
    if (!mSim || !mSim->mRules) return false;
    auto* bp=mSim->mRules->FindUnit(RResId(name));
    return bp && unit.CanBuild(*bp);
}

bool Unit::IsMovingOrBuilding() const {
    if (mNavigator && HasUnitMotion() && int(mNavigator->GetStatus())!=0) return true;
    return mBuilder && mBuilder->HasBuildCommand();
}

void CAiBrain::GetAvailableFactories(CommandUnits& out,const gpg::Vector3& pos,float range) const {
    if (!mArmy || !mSim || !mSim->mRules) return;
    auto& rules=*mSim->mRules;
    const auto& mobile=rules.LookupCategory("MOBILE");
    auto fixed=rules.LookupCategory("FACTORY")-mobile;
    auto factories=mArmy->CollectUnits(fixed);
    for (auto* entity:factories.mMembers) {
        auto* u=static_cast<Unit*>(entity);
        if (!u || u->IsDead() || u->IsDestroyed() || !u->mBuilder || !u->mBuilder->IsEnabled() ||
            u->IsBeingBuilt() || u->IsMovingOrBuilding()) continue;
        if (range>0) {
            float z=pos.z-u->GetPosition().z;
            float x=pos.x-u->GetPosition().x;
            if (std::sqrt(double(z*z+x*x))>range) continue;
        }
        out.Insert(u);
    }
}

namespace ai_lua {
namespace {
int DecideWhatToBuild(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {           // 0x641770
    auto* builder=Unit::Require(L,2);
    const char* type=String(L,3);
    if (lua_istable(L,4)) for (unsigned i=1;i<=LuaLength(L,4);++i) {
        lua_rawgeti(L,4,int(i));
        if (!lua_istable(L,-1)) throw LuaRuntimeError("expected a table of building types");
        lua_rawgeti(L,-1,1);
        bool match=!_stricmp(String(L,-1),type);
        lua_pop(L,1);
        if (match) for (unsigned j=2;j<=LuaLength(L,-1);++j) {
            lua_rawgeti(L,-1,int(j));
            bool canBuild=brain.CanBuild(*builder,String(L,-1));
            lua_pop(L,1);
            if (canBuild) {
                // The return is the original table slot. String conversion
                // above only affects the temporary candidate.
                lua_rawgeti(L,-1,int(j));
                return 1;
            }
        }
        lua_pop(L,1);
    }
    lua_pushnil(L);
    return 1;
}

int NumCurrentlyBuilding(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {        // 0x643240
    const auto& target=AsEntityCategory(LuaObject(L,2));
    const auto& builders=AsEntityCategory(LuaObject(L,3));
    auto entries=Army(brain).CollectUnits(builders);
    unsigned count=0;
    for (auto* entity:entries.mMembers) {
        const auto* u=static_cast<Unit*>(entity);
        if (!u || u->IsDead() || u->IsDestroyed() || !(u->HasState(5) || u->HasState(6))) continue;
        auto* beingBuilt=u->mBuildTarget.Get();
        auto* unit=beingBuilt ? beingBuilt->AsUnit():nullptr;
        auto* bp=unit ? unit->GetUnitBlueprint():nullptr;
        if (bp && target.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) ++count;
    }
    lua_pushnumber(L,float(count));
    return 1;
}

int GetAvailableFactories(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {      // 0x6434e0
    gpg::Vector3 position{};
    float radius=0;
    if (lua_gettop(L)>2) {
        position=SCR_ReadVector3(LuaObject(L,2));
        radius=LuaArgument(L,3).ToNumber();
    }
    UnitSet factories;
    brain.GetAvailableFactories(factories,position,radius);
    Push(L,factories.ToLua(L));
    return 1;
}

int IsAnyEngineerBuilding(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {      // 0x644770
    const auto& target=AsEntityCategory(LuaObject(L,2));
    if (!brain.mSim || !brain.mSim->mRules) throw LuaRuntimeError("simulation has no rules");
    auto engineers=Army(brain).CollectUnits(brain.mSim->mRules->LookupCategory("ENGINEER"));
    for (auto* entity:engineers.mMembers) {
        const auto* u=static_cast<Unit*>(entity);
        if (!u || u->IsDead() || !u->HasState(5)) continue;
        auto* current=u->mBuildTarget.Get();
        auto* bp=current ? current->mConstant.mBlueprint:nullptr;
        if (bp && target.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) {
            lua_pushboolean(L,1);
            return 1;
        }
    }
    lua_pushboolean(L,0);
    return 1;
}
} // namespace

const LuaBinding decideBuild[]{
    {"DecideWhatToBuild","brain:DecideWhatToBuild(builder, type, buildingTypes)",Method<DecideWhatToBuild>}
};
const LuaBinding builderQueries[]{
    {"NumCurrentlyBuilding","brain:NumCurrentlyBuilding( entityCategoryOfBuildee, entityCategoryOfBuilder )",Method<NumCurrentlyBuilding>},
    {"GetAvailableFactories","brain:GetAvailableFactories()",Method<GetAvailableFactories>}
};
const LuaBinding engineerQuery[]{
    {"IsAnyEngineerBuilding","brain:IsAnyEngineerBuilding(category)",Method<IsAnyEngineerBuilding>}
};
} // namespace ai_lua
} // namespace Moho

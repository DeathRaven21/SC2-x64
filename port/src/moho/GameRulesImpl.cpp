#include "GameRulesImpl.h"
#include "EffectBlueprint.h"
#include "LuaTransfer.h"
#include "ProjectileBlueprint.h"
#include "SkirmishBlueprint.h"
#include "UnitBlueprint.h"
#include "gpg/Hash.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
template<class T> T* Lookup(const BlueprintIndex<T>& index,const RResId& id) {
    if (id.mName.empty()) return nullptr;
    // The original temporary std::string is constructed from the C string.
    auto it=index.find(id.mName.c_str());
    return it==index.end() ? nullptr : it->second;
}

template<class T> T* Lookup(const RuleEffectIndex<T>& index,const std::string& name) {
    if (name.empty()) return nullptr;
    // Unlike the ordered maps, these use the entire string and only its hash.
    auto it=index.find(gpg::HashBytes(name.data(),unsigned(name.size())));
    return it==index.end() ? nullptr : it->second;
}

struct RestoreTop {
    lua_State* state;
    int top=lua_gettop(state);
    ~RestoreTop() { lua_settop(state,top); }
};
}

RRuleGameRulesImpl::~RRuleGameRulesImpl() {                                    // 0x5b38b0 / 0x5b3e00
    // Destroy in ordinal order while the script state and indices are live.
    for (auto& entry:mBlueprints) entry.reset();
    mBeams.DestroyOwned();
    mEmitters.DestroyOwned();
    mTrails.DestroyOwned();
}

RRuleGameRulesImpl::RRuleGameRulesImpl(lua_State* state)
    : CDiskWatchListener(nullptr,"*.bp"),mState(state) {
    if (!mState) throw LuaRuntimeError("missing game rules state");
}

RBlueprint* RRuleGameRulesImpl::AtOrdinal(int index) const {
    if (index<0 || std::size_t(index)>=mBlueprints.size()) return nullptr;
    return mBlueprints[index].get();
}

LuaObject RRuleGameRulesImpl::GetBlueprint(lua_State* target,int ordinal) {
    std::lock_guard guard(mMutex);
    RestoreTop restore{mState};
    lua_getglobal(mState,"__blueprints");
    if (!lua_istable(mState,-1)) throw LuaRuntimeError("Attempt to index non-table value: __blueprints");
    lua_rawgeti(mState,-1,ordinal);
    return LuaCopyObject(LuaObject(mState,-1),target);
}

bool RRuleGameRulesImpl::ResolveName(std::string& path) {
    RestoreTop restore{mState};
    lua_getglobal(mState,"__active_mods");
    if (!lua_toboolean(mState,-1)) return false;
    if (!lua_istable(mState,-1)) throw LuaRuntimeError("Attempt to index non-table value: __active_mods");
    for (int i=1;;++i) {
        lua_rawgeti(mState,-1,i);
        if (!lua_toboolean(mState,-1)) return false;
        if (!lua_istable(mState,-1)) throw LuaRuntimeError("Attempt to index non-table mod entry");
        lua_pushliteral(mState,"shadowdir");
        lua_rawget(mState,-2);
        if (lua_toboolean(mState,-1)) {
            if (const char* dir=lua_tostring(mState,-1)) {
                auto first=path.find(dir);
                if (first!=std::string::npos) {
                    path.erase(0,first+std::char_traits<char>::length(dir));
                    return true;
                }
            }
        }
        lua_pop(mState,2);
    }
}

RUnitBlueprint* RRuleGameRulesImpl::FindUnit(const RResId& id) {
    return Lookup(mUnits,id);
}
RProjectileBlueprint* RRuleGameRulesImpl::FindProjectile(const RResId& id) {
    return Lookup(mProjectiles,id);
}
RPropBlueprint* RRuleGameRulesImpl::FindProp(const RResId& id) {
    return Lookup(mProps,id);
}
RMeshBlueprint* RRuleGameRulesImpl::FindMesh(const RResId& id) {
    return Lookup(mMeshes,id);
}
RAbilityBlueprint* RRuleGameRulesImpl::FindAbility(const RResId& id) {
    return Lookup(mAbilities,id);
}
RWeaponBlueprint* RRuleGameRulesImpl::FindWeapon(const RResId& id) {
    return Lookup(mWeapons,id);
}
RAnimTreeBlueprint* RRuleGameRulesImpl::FindAnimTree(const RResId& id) {
    return Lookup(mAnimTrees,id);
}
RRawAnimBlueprint* RRuleGameRulesImpl::FindRawAnim(const RResId& id) {
    return Lookup(mRawAnims,id);
}
RAnimPackBlueprint* RRuleGameRulesImpl::FindAnimPack(const RResId& id) {
    return Lookup(mAnimPacks,id);
}
REntityCostumeBlueprint* RRuleGameRulesImpl::FindCostume(const RResId& id) {
    return Lookup(mCostumes,id);
}
REntityCostumeSetBlueprint* RRuleGameRulesImpl::FindCostumeSet(const RResId& id) {
    return Lookup(mCostumeSets,id);
}
RVendorBlueprint* RRuleGameRulesImpl::FindVendor(const RResId& id) {
    return Lookup(mVendors,id);
}
RVendorCostumeItemBlueprint* RRuleGameRulesImpl::FindVendorCostumeItem(const RResId& id) {
    return Lookup(mVendorCostumeItems,id);
}
RVendorWeaponItemBlueprint* RRuleGameRulesImpl::FindVendorWeaponItem(const RResId& id) {
    return Lookup(mVendorWeaponItems,id);
}
RAiSkirmishEngineerBlueprint* RRuleGameRulesImpl::FindSkirmishEngineer(const RResId& id) {
    return Lookup(mSkirmishEngineers,id);
}
RAiSkirmishFactoryBlueprint* RRuleGameRulesImpl::FindSkirmishFactory(const RResId& id) {
    return Lookup(mSkirmishFactories,id);
}
RAiSkirmishFormBlueprint* RRuleGameRulesImpl::FindSkirmishForm(const RResId& id) {
    return Lookup(mSkirmishForms,id);
}
RPlatoonBlueprint* RRuleGameRulesImpl::FindPlatoon(const RResId& id) {
    return Lookup(mPlatoons,id);
}
RAiSkirmishResponseBlueprint* RRuleGameRulesImpl::FindSkirmishResponse(const RResId& id) {
    return Lookup(mSkirmishResponses,id);
}
RAiSkirmishBaseBlueprint* RRuleGameRulesImpl::FindSkirmishBase(const RResId& id) {
    return Lookup(mSkirmishBases,id);
}
RAiSkirmishArchetypeBlueprint* RRuleGameRulesImpl::FindSkirmishArchetype(const RResId& id) {
    return Lookup(mSkirmishArchetypes,id);
}

REntityBlueprint* RRuleGameRulesImpl::FindEntity(const RResId& id) {
    if (auto* unit=FindUnit(id)) return unit;
    if (auto* projectile=FindProjectile(id)) return projectile;
    return FindProp(id);
}

RAiSkirmishItemBlueprint* RRuleGameRulesImpl::FindSkirmishItem(const RResId& id) {
    if (id.mName.empty()) return nullptr;
    if (auto* engineer=FindSkirmishEngineer(id)) return engineer;
    if (auto* factory=FindSkirmishFactory(id)) return factory;
    return FindSkirmishForm(id);
}

REmitterBlueprint* RRuleGameRulesImpl::FindEmitterId(const RResId& id) {
    return Lookup(mEmitters,id.mName);
}
REmitterBlueprint* RRuleGameRulesImpl::FindEmitter(const std::string& name) {
    return Lookup(mEmitters,name);
}
RBeamBlueprint* RRuleGameRulesImpl::FindBeam(const RResId& id) {
    return Lookup(mBeams,id.mName);
}
RTrailBlueprint* RRuleGameRulesImpl::FindTrailId(const RResId& id) {
    return Lookup(mTrails,id.mName);
}
RTrailBlueprint* RRuleGameRulesImpl::FindTrail(const std::string& name) {
    return Lookup(mTrails,name);
}
REffectBlueprint* RRuleGameRulesImpl::FindEffect(const RResId& id) {
    if (id.mName.empty()) return nullptr;
    if (auto* emitter=FindEmitterId(id)) return emitter;
    if (auto* beam=FindBeam(id)) return beam;
    return FindTrailId(id);
}

} // namespace Moho

#include "EntityMarkerLua.h"
#include "AiReconDB.h"
#include "AniLuaInternal.h"
#include "EntityBoneLua.h"
#include "AniPose.h"
#include "EntityClass.h"
#include "EntityDB.h"
#include "EntityLua.h"
#include "LuaDiagnostic.h"
#include "ScriptObjectCast.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "SimSpawn.h"
#include "Unit.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

unsigned MarkerOwner(lua_State* L) {
    if (!lua_istable(L,2)) return 0xff;
    lua_pushliteral(L,"Owner");
    lua_rawget(L,2);
    lua_pushliteral(L,"Army");
    lua_rawget(L,2);
    unsigned index=0xff;
    // A numeric Owner is zero-based. Army uses the script's one-based index
    // and is only considered when Owner is absent.
    LuaArgument owner(L,-2),army(L,-1);
    if (owner.IsNumber()) index=unsigned(owner.ToInteger());
    else if (!owner.IsNil()) {
        auto* e=RequireScriptObject<Entity>(L,-2,true);
        if (e && e->mArmy) index=e->mArmy->mConstant.mIndex;
    } else if (!army.IsNil()) index=unsigned(army.ToInteger())-1;
    lua_pop(L,2);
    return index;
}

int CreateEntity(lua_State* L) {                                              // 0x77fac0
    auto& sim=RequireLuaSimulation(L);
    if (!sim.mEntities || !sim.mSpawn || !lua_istable(L,1))
        throw LuaRuntimeError("Entity construction requires a simulation and a table");
    unsigned prefix=(MarkerOwner(L)|0x500u)<<20;
    auto& db=*sim.mEntities;
    LuaObject table(L,1);
    auto id=db.Allocate(prefix);
    std::unique_ptr<Entity> entity;
    try {
        entity=std::make_unique<Entity>(sim,table,id);
    } catch (...) {
        for (auto& entry:db.ArmyRange(prefix>>20))
            if (entry.first==id.value && !entry.second) { db.Release(id);break; }
        throw;
    }
    auto* marker=sim.mSpawn->Adopt(std::move(entity));
    if (!marker->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int AmbientReverb(lua_State* L) {                                             // 0x897af0
    auto* name=LuaArgument(L,1).ToString();
    auto& sim=RequireLuaSimulation(L);
    if (name && *name) {
        STISoundRequest request(name);
        request.mKind=4;
        AppendSoundRequest(sim.mSounds,request);
    }
    return 1; // The binder returns the existing top argument.
}

int PlaySound(lua_State* L) {                                                 // 0x777130
    auto& sim=RequireLuaSimulation(L);
    auto& entity=*Entity::Require(L,1);
    const char* name=lua_tostring(L,2);
    if (!name || !*name) return 0;
    auto index=sim.mFocusArmy;
    bool cull=lua_isnoneornil(L,3) || lua_toboolean(L,3);
    if (cull && index!=~0u &&
        !VisibleToArmy(entity,index<sim.mArmies.size() ? sim.mArmies[index]:nullptr)) return 0;
    STISoundRequest request(name);
    request.mKind=1;
    request.mPosition=entity.mVariable.mTransform28.position;
    if (entity.mArmy) request.mArmy=unsigned(entity.mArmy->mVariable.mFaction)+1;
    if (entity.ArmyIndex()==index && entity.HasCategory("HERO")) request.mHero=true;
    AppendSoundRequest(sim.mSounds,request);
    return 0;
}

int IsValidBone(lua_State* L) {                                               // 0x7745d0
    auto& entity=*Entity::Require(L,1);
    LuaArgument arg(L,2);
    int index=LuaBoneIndex(entity,arg);
    int minimum=lua_toboolean(L,3) ? -1 : 0;
    bool valid=arg.IsNumber() ? (index>=minimum && index<entity.BoneCount()) : index!=-1;
    lua_pushboolean(L,valid);
    return 1;
}

int AddSparseBone(lua_State* L) {                                             // 0x7c4640
    auto& unit=*Unit::Require(L,1);
    int index=LuaBoneIndex(unit,LuaArgument(L,2));
    if (auto* pose=unit.CurrentPose()) pose->MarkAnimated(index);
    return 0;
}

int AmbientSound(lua_State* L) {                                              // 0x777430
    auto& entity=*Entity::Require(L,1);
    auto* event=LuaArgument(L,2).ToString();
    auto* tag=lua_isnoneornil(L,3) ? "default":LuaArgument(L,3).ToString();
    if (!tag) throw LuaRuntimeError("Expected a loop tag");
    if (!event || *event) SetEntityAmbientSound(entity,event,tag);
    return 0;
}

template<bool visible> int BoneVisibility(lua_State* L) {                     // 0x7d6600, 0x7d6800
    auto& unit=*Unit::Require(L,1);
    int index=LuaBoneIndex(unit,LuaArgument(L,2));
    if (auto* pose=unit.CurrentPose())
        if (auto* bone=pose->Bone(index)) bone->SetVisible(visible,LuaArgument(L,3).ToBoolean());
    return 0;
}

const LuaBinding create{"_c_CreateEntity","_c_CreateEntity(spec)",Invoke<CreateEntity>};
const LuaBinding reverb{"SetAmbientReverb","SetAmbientReverb(preset name)",Invoke<AmbientReverb>};
const LuaBinding ambient{"SetAmbientSound","Entity:SetAmbientSound(eventname, looptag)",Invoke<AmbientSound>};
const LuaBinding play{"PlaySound","Entity:PlaySound(eventname,cull)",Invoke<PlaySound>};
const LuaBinding valid{"IsValidBone","Entity:IsValidBone(nameOrIndex,allowNil=false)",Invoke<IsValidBone>};
const LuaBinding visibility[]={
    {"AddSparseBone","Unit:AddSparseBone([string boneName | int boneIndex])",Invoke<AddSparseBone>},
    {"ShowBone","ShowBone(self,bone,affectChildren)",Invoke<BoneVisibility<true>>},
    {"HideBone","HideBone(self,bone,affectChildren)",Invoke<BoneVisibility<false>>},
};
} // namespace

void SetEntityAmbientSound(Entity& e,const char* event,const std::string& tag) {
    // A published snapshot may still own the old loop map. Replace it only
    // for a real change, and release it when the last loop goes away.
    auto& current=e.mVariable.mStrings;
    bool found=current && current->find(tag)!=current->end();
    if (event ? found && current->at(tag)==event : !found) return;
    if (!event && current->size()==1) current.reset();
    else {
        auto next=current ? std::make_shared<STIStringMap>(*current):std::make_shared<STIStringMap>();
        if (event) (*next)[tag]=event;
        else next->erase(tag);
        current=std::move(next);
    }
    if (e.mSim) e.mDirty.MoveToTailOf(&e.mSim->mDirty);                         // 0x75c6b0
}

EntityMarkerBindings::EntityMarkerBindings(LuaInitGroups& groups,Sim* sim) {
    Unit::RegisterReflection();
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,create,"<global>",nullptr,sim));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,valid,"Entity",&EntityMethods()));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,play,"Entity",&EntityMethods(),sim));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,ambient,"Entity",&EntityMethods()));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,reverb,"<global>",nullptr,sim));
    for (auto& fn:visibility)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"Unit",&UnitMethods()));
}
} // namespace Moho

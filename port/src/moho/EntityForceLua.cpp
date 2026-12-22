#include "EntityForceLua.h"
#include "AniLuaInternal.h"
#include "EntityLua.h"
#include "EntitySpatial.h"
#include "LuaDiagnostic.h"
#include "NavigationIndex.h"
#include "PhysBody.h"
#include "ReconBlip.h"
#include "SimArmy.h"
#include "SimLuaContext.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

gpg::Vector3 Triple(lua_State* L,int i) {
    return {LuaArgument(L,i).ToNumber(),LuaArgument(L,i+1).ToNumber(),LuaArgument(L,i+2).ToNumber()};
}

template<bool local>
int AddImpulse(lua_State* L) {                                               // 0x77b700, 0x77b9b0
    auto* entity=Entity::Require(L,1);
    auto impulse=Triple(L,2);
    auto point=Triple(L,5);
    auto* unit=entity->AsUnit();
    auto* body=unit ? unit->mBody.get() : entity->mSpatial ? entity->mSpatial->body.get() : nullptr;
    if (body) {
        if constexpr (local) body->LocalImpulse(impulse,point);
        else body->Impulse(impulse,point);
    }
    return 0;
}

unsigned AllianceMask(const IArmy& army,EAlliance alliance) {                 // 0x780730
    if (unsigned(alliance)>=3) return 0;
    auto& members=army.mVariable.mSets[alliance];
    unsigned mask=0;
    for (auto i=members.GetNext(~0u);i!=members.Max();i=members.GetNext(i))
        mask|=1u<<(i&31);
    return mask;
}

unsigned AgentMask(lua_State* L,Entity& entity) {                            // 0x77bc80
    if (lua_gettop(L)!=4) return ~0u;
    auto* unit=entity.AsUnit();
    if (!unit)
        if (auto* blip=entity.AsBlip()) unit=blip->mSource.Get();
    auto* army=unit ? unit->mArmy:nullptr;
    EAlliance alliance{};
    auto* name=LuaArgument(L,4).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&alliance),name ? name:"");
    return army ? AllianceMask(*army,alliance):0;
}

float Parameter(LuaArgument arg) {
    // An explicit nil is the default. An absent parameter converts to zero.
    return arg.IsNil() ? 1.f:arg.ToNumber();
}

template<bool falloff>
int AddAgentForce(lua_State* L) {                                            // 0x77bdd0, 0x77c010
    auto& sim=RequireLuaSimulation(L);
    auto* entity=Entity::Require(L,1);
    float radius=Parameter(LuaArgument(L,2));
    float force=Parameter(LuaArgument(L,3));
    unsigned mask=AgentMask(L,*entity);
    auto p=entity->mVariable.mTransform28.position;
    if (auto* planner=dynamic_cast<NavigationPlanner*>(sim.mGroupPlanner))
        planner->PushAway({p.x,p.z},radius,force,mask,falloff);
    return 0;
}

template<bool falloff>
int AddAgentForceAt(lua_State* L) {                                          // 0x897570, 0x8977b0
    auto& sim=RequireLuaSimulation(L);
    float x=LuaArgument(L,1).ToNumber();
    float z=LuaArgument(L,2).ToNumber();
    float radius=Parameter(LuaArgument(L,3));
    float force=Parameter(LuaArgument(L,4));
    if (auto* planner=dynamic_cast<NavigationPlanner*>(sim.mGroupPlanner))
        planner->PushAway({x,z},radius,force,~0u,falloff);
    return 0;
}

const LuaBinding globals[]={
    {"AddAgentFalloffForce","AddAgentFalloffForce( xPos, zPos, radius, force )",Invoke<AddAgentForceAt<true>>},
    {"AddAgentConstantForce","AddAgentConstantForce( xPos, zPos, radius, force )",Invoke<AddAgentForceAt<false>>},
};

const LuaBinding methods[]={
    {"AddLocalImpulse","AddLocalImpulse(self, Ix, Iy, Iz, Px, Py, Pz)",Invoke<AddImpulse<true>>},
    {"AddWorldImpulse","AddWorldImpulse(self, Ix, Iy, Iz, Px, Py, Pz)",Invoke<AddImpulse<false>>},
    {"AddAgentFalloffForce","AddAgentFalloffForce( radius, force, [alliance] )",Invoke<AddAgentForce<true>>},
    {"AddAgentConstantForce","AddAgentConstantForce( radius, force, [alliance] )",Invoke<AddAgentForce<false>>},
};
} // namespace

EntityForceBindings::EntityForceBindings(LuaInitGroups& groups,Sim* sim) {
    Entity::RegisterReflection();
    SIM_RegisterEnums();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Entity",&EntityMethods(),sim));
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho

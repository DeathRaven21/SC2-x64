#include "LightLua.h"
#include "AniLuaInternal.h"
#include "DynamicLightPool.h"
#include "EntityBoneLua.h"
#include "EntitySpatial.h"
#include "ReconBlip.h"
#include "Unit.h"
#include "UnitLifecycle.h"
#include "Sim.h"
#include "SimLuaContext.h"

namespace Moho {
namespace {
using ani_lua::Invoke;
int Create(lua_State* L) {                                                    // 0x7554c0
    auto& sim=RequireLuaSimulation(L);
    LuaStack args(L);
    DynamicLight light;
    light.position={args[1].ToNumber(),args[2].ToNumber(),args[3].ToNumber()};
    light.direction={args[4].ToNumber(),args[5].ToNumber(),args[6].ToNumber()};
    light.radius=args[7].ToNumber();
    light.index=args[8].ToInteger();
    light.fadeInTime=args[9].ToNumber();
    light.duration=args[10].ToNumber();
    light.fadeOutTime=args[11].ToNumber();
    light.handle=light.id=DynamicLightPool::Get().Allocate();
    try { sim.mNewLights.push_back(light); }
    catch (...) { DynamicLightPool::Get().Release(light.id);throw; }
    lua_pushnumber(L,float(light.handle));
    return 1;
}
int Destroy(lua_State* L) {                                                   // 0x755840
    // The render consumer receives the removal before it releases the ID.
    auto& sim=RequireLuaSimulation(L);
    sim.mRemovedLights.push_back(unsigned(LuaArgument(L,1).ToInteger()));
    return 0;
}
template<class Visit> void WithReconCopies(Entity& entity,Visit visit) {
    visit(entity);
    auto* unit=entity.AsUnit();
    if (!unit || !unit->mLifecycle) return;
    const auto& links=unit->mLifecycle->mReconBlips;
    for (auto p=links.end();p!=links.begin();) visit(**--p);
}

int CreateAttached(lua_State* L) {                                             // 0x755940
    auto& entity=*Entity::Require(L,1);
    auto& sim=RequireLuaSimulation(L);
    LuaStack args(L);
    DynamicLight light;
    light.direction={-0.f,-1.f,-0.f};
    light.radius=args[3].ToNumber();
    light.index=args[4].ToInteger();
    light.fadeInTime=args[5].ToNumber();
    light.duration=args[6].ToNumber();
    light.fadeOutTime=args[7].ToNumber();
    light.bone=LuaBoneIndex(entity,args[2]);
    WithReconCopies(entity,[&](Entity& e) {
        if (!e.mSpatial) e.mSpatial=std::make_unique<EntitySpatialState>();
        auto& lights=e.mSpatial->lights;
        light.entity=e.mConstant.mEntity;
        light.id=DynamicLightPool::Get().Allocate();
        if (&e==&entity) light.handle=light.id;
        try {
            lights.push_back(light);
            try { sim.mNewLights.push_back(light); }
            catch (...) { lights.pop_back(); throw; }
        }
        catch (...) { DynamicLightPool::Get().Release(light.id); throw; }
    });
    lua_pushnumber(L,float(light.handle));
    return 1;
}

unsigned RemoveLight(Entity& e,unsigned handle) {                              // 0x760040
    if (!e.mSpatial) return ~0u;
    auto& lights=e.mSpatial->lights;
    for (auto it=lights.begin();it!=lights.end();++it) if (it->handle==handle) {
        const auto id=it->id;
        lights.erase(it);
        return id;
    }
    return ~0u;
}

int DestroyAttached(lua_State* L) {                                           // 0x755d70
    auto& entity=*Entity::Require(L,1);
    auto& sim=RequireLuaSimulation(L);
    const unsigned handle=unsigned(LuaArgument(L,2).ToInteger());
    WithReconCopies(entity,[&](Entity& e) {
        sim.mRemovedLights.push_back(RemoveLight(e,handle));                  // 0x756910
    });
    return 0;
}

const LuaBinding globals[]={
    {"CreateLight","lightHandle = CreateLight( position x, y, z, direction x, y, z, radius, lightindex, "
        "fadeInTime, duration, fadeOutTime ) - Create a dynamic light source.",Invoke<Create>},
    {"DestroyLight","DestroyLight( lighthandle ) - Destroy a dynamic light.",Invoke<Destroy>},
    {"CreateAttachLight","lightHandle = CreateAttachLight( entity, boneName or boneIndex, radius, lightindex, "
        "fadeInTime, duration, fadeOutTime ) - Create a dynamic light source attach to an entity.",Invoke<CreateAttached>},
    {"DestroyAttachLight","DestroyAttachLight( entity, lighthandle ) - Destroy a dynamic light that is attached to an entity.",
        Invoke<DestroyAttached>},
};
} // namespace

LightLuaBindings::LightLuaBindings(LuaInitGroups& groups,Sim* sim) {
    Entity::RegisterReflection();
    for (auto& entry:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,entry,"<global>",nullptr,sim));
}
} // namespace Moho

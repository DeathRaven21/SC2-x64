#include "CollisionBeamLua.h"
#include "AniLuaInternal.h"
#include "CollisionBeam.h"
#include "EntityAttach.h"
#include "EntityBoneLua.h"
#include "EntityDB.h"
#include "EntityLua.h"
#include "EntityScript.h"
#include "LuaDiagnostic.h"
#include "SimSpawn.h"
#include "Unit.h"
#include "UnitWeapon.h"

namespace Moho {
LuaMetatableFactory& CollisionBeamMethods() {
    static LuaMetatableFactory factory{LuaSaveSlot::CollisionBeam};
    return factory;
}

namespace {
using ani_lua::Invoke;
CollisionBeam& Beam(lua_State* L) { return *RequireScriptObject<CollisionBeam>(L,1); }

LuaArgument Field(lua_State* L,const char* key) {
    lua_pushstring(L,key);
    lua_rawget(L,2);
    return LuaArgument(L,lua_gettop(L));
}
int Count(lua_State* L,const char* key,int fallback) {
    auto value=Field(L,key);
    int count=value.IsNil()?fallback:value.ToInteger();
    lua_pop(L,1);
    return count;
}
int Bone(lua_State* L,const char* key,const Entity& e) {
    int index=LuaBoneIndex(e,Field(L,key));
    lua_pop(L,1);
    return index;
}
int Create(lua_State* L) {                                                    // 0x759540
    if (!lua_istable(L,1) || !lua_istable(L,2))
        throw LuaRuntimeError("expected beam and specification tables");
    Field(L,"Weapon");
    auto& weapon=*RequireScriptObject<UnitWeapon>(L,-1);
    lua_pop(L,1);
    auto* sim=weapon.mSim;
    auto* unit=weapon.mUnit;
    if (!sim || !unit || !sim->mEntities || !sim->mSpawn)
        throw LuaRuntimeError("beam creation requires a live weapon and simulation");
    auto& db=*sim->mEntities;
    unsigned prefix=(unit->ArmyIndex()|0x500u)<<20;
    auto id=db.Allocate(prefix);
    std::unique_ptr<CollisionBeam> object;
    try {
        object=std::make_unique<CollisionBeam>(*sim,weapon,LuaObject(L,1),id);
    } catch (...) {
        for (auto& entry:db.ArmyRange(prefix>>20))
            if (entry.first==id.value && !entry.second) { db.Release(id);break; }
        throw;
    }
    auto& beam=*object;
    sim->mSpawn->Adopt(std::move(object));
    // OnCreate precedes both the spec assignments and the parent link.
    CallEntityMethod(beam,"OnCreate",beam.Table());
    beam.mInterval=Count(L,"CollisionCheckInterval",0);
    beam.mHitsPerCheck=Count(L,"HitsPerCheck",1);
    beam.mSpread=Count(L,"Spread",0);
    int child=Bone(L,"BeamBone",beam);
    int parent=Bone(L,"OtherBone",*unit);
    AttachEntity(beam,*unit,parent,child,{{1,0,0,0},{}});
    lua_pushvalue(L,1);
    return 1;
}
int SetBeamFx(lua_State* L) {                                                // 0x759b00
    auto& beam=Beam(L);
    auto* emitter=RequireScriptObject<IEffect>(L,2);
    bool check=lua_gettop(L)<3 || LuaArgument(L,3).ToBoolean();
    beam.mEmitter.Set(emitter);
    if (check && beam.mWeapon.Get()) beam.CheckCollision();
    return 0;
}
template<bool value> int Change(lua_State* L) {                               // 0x759d10, 0x759e50
    auto& beam=Beam(L);
    CallEntityMethod(beam,value?"OnEnable":"OnDisable");
    beam.SetEnabled(value);
    return 0;
}
int IsEnabled(lua_State* L) {                                                // 0x759f90
    lua_pushboolean(L,Beam(L).mEnabled);
    return 1;
}
int GetLauncher(lua_State* L) {                                              // 0x75a0d0
    auto* w=Beam(L).mWeapon.Get();
    if (!w || !w->mUnit || !w->mUnit->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int IsCollisionBeam(lua_State* L) {                                         // 0x899a80
    auto* beam=Entity::Require(L,1)->AsCollisionBeam();
    if (!beam || !beam->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

const LuaBinding isBeam{"IsCollisionBeam","CollisionBeam = IsCollisionBeam(entity)",Invoke<IsCollisionBeam>};
const LuaBinding methods[]={
    {"__init","beam = CreateCollisionBeam(spec)\nspec is a table with the following fields defined:\n"
              "    spec.Weapon = <weapon to attach to>\n"
              "    spec.OtherBone = <bone of weapon's unit to attach to>\n"
              "    spec.CollisionCheckInterval = <interval in ticks>\n"
              "    spec.BeamBone = <which end of beam to attach>\t"
              "spec.HitsPerCheck = <number of collisions per check>\t"
              "spec.Spread = <amount of spread per collision check>",Invoke<Create>},
    {"SetBeamFx","CollisionBeamEntity:SetBeamFx(beamEmitter, checkCollision) -- set an emitter to be controlled by this beam. Its length parameter will be set from the beam entity's collision distance.",Invoke<SetBeamFx>},
    {"Disable","CollisionBeamEntity:Disable()",Invoke<Change<false>>},
    {"Enable","CollisionBeamEntity:Enable()",Invoke<Change<true>>},
    {"IsEnabled","bool = CollisionBeamEntity:IsEnabled()",Invoke<IsEnabled>},
    {"GetLauncher","CollisionBeamEntity:GetLauncher()",Invoke<GetLauncher>},
};
} // namespace

CollisionBeamBindings::CollisionBeamBindings(LuaInitGroups& g)
    : mClass(g.sim,"moho.CollisionBeamEntity",CollisionBeamMethods(),"CollisionBeamEntity"),
      mBase(g.sim,CollisionBeamMethods(),EntityMethods(),"CollisionBeamEntity","derived from Entity") {
    CollisionBeam::RegisterReflection();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(g.sim,m,"CollisionBeamEntity",&CollisionBeamMethods()));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(g.sim,isBeam));
}
} // namespace Moho

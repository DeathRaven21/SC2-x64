#include "ShieldLua.h"
#include "AniLuaInternal.h"
#include "EntityAttach.h"
#include "EntityLua.h"
#include "EntityMesh.h"
#include "GridLine.h"
#include "LuaVectors.h"
#include "Shield.h"
#include "SimSpawn.h"
#include "SimLuaContext.h"
#include "../gpg/FloatMath.h"

namespace Moho {
LuaMetatableFactory& ShieldMethods() {                                        // 0x8ab4f0
    static LuaMetatableFactory factory{LuaSaveSlot::Shield};
    return factory;
}

void Shield::Activate() {                                                     // 0x8ab030
    SetCollision(true);
    SetEntityDisplayFlag(*this,true);
    SetOwnerTexture(true);
    mActive=true;
    SyncOwnerHealth(mVariable.mUnknown1C[0]);
}
void Shield::Deactivate() {                                                   // 0x8ab1b0
    mActive=false;
    SetCollision(false);
    SetEntityDisplayFlag(*this,false);
    DeactivatePanels();
    SetOwnerTexture(false);
    SyncOwnerHealth(0);
}

namespace {
using State=lua_State*;
using ani_lua::Invoke;
Shield& Field(State L) { return *RequireScriptObject<Shield>(L,1); }          // 0x8ac1d0

// The Lua binding receives the new object's table first and its spec
// second. Get fields directly from the spec, bypassing its metatable.
LuaArgument Key(State L,int index,const char* name) {
    lua_pushstring(L,name);
    lua_rawget(L,index);
    return LuaArgument(L,lua_gettop(L));
}
float Number(State L,const char* name,float def=0) {
    auto field=Key(L,2,name);
    float value=field.IsNil()?def:field.ToNumber();
    lua_pop(L,1);
    return value;
}
std::string Name(State L,int index,const char* name) {
    auto* field=Key(L,index,name).ToString();
    std::string value=field?field:"";
    lua_pop(L,1);
    return value;
}

int Create(State L) {                                                         // 0x8a9820
    auto& sim=RequireLuaSimulation(L);
    if (!sim.mSpawn) throw LuaRuntimeError("shield creation requires an entity owner");
    if (!lua_istable(L,1) || !lua_istable(L,2)) throw LuaRuntimeError("expected shield and spec tables");
    ShieldCreationData data;
    data.mSize={Number(L,"SizeX",1),Number(L,"SizeY",1),Number(L,"SizeZ",1)};
    gpg::Vector3 parentOffset{Number(L,"ParentOffsetX"),Number(L,"ParentOffsetY"),Number(L,"ParentOffsetZ")};
    data.mHealth=Number(L,"Health",1);
    data.mRegenRate=Number(L,"RegenRate");
    data.mDamageAbsorb=Number(L,"DamageAbsorb");
    data.mReflectChance=Number(L,"ReflectChance");
    auto mesh=Name(L,2,"MeshBlueprint");
    data.mOwnerTexture=Name(L,2,"OwnerShieldTextureSet");
    float scale=Number(L,"DrawScale",1);
    auto owner=Key(L,2,"Owner");
    if (!owner.IsNil()) data.mOwner=RequireScriptObject<Entity>(L,-1,true);
    lua_pop(L,1);
    if (!data.mOwner || !data.mOwner->mArmy) throw LuaRuntimeError("shield creation requires a live owner with an army");
    auto shape=Name(L,2,"CollisionShape");
    if (!shape.empty()) {
        int value=0;
        auto* type=static_cast<const gpg::REnumType*>(gpg::RTYPE_Of<ECollisionShape>()->IsEnumType());
        type->GetEnumValue(shape.c_str(),&value);
        data.mShape=ECollisionShape(value);
    }
    data.mArmy=data.mOwner->ArmyIndex();
    data.mMesh.Assign(mesh.c_str());
    data.mTable=LuaObject(L,1);
    auto shield=std::make_unique<Shield>(sim,data);
    shield->SetPending(data.mOwner->mVariable.mTransform28,1);
    shield->ApplyPending();
    shield->ApplyPending();
    shield->mVariable.mUnknown0C={scale,scale,scale};
    shield->mDirty.MoveToTailOf(&sim.mDirty);
    AttachEntity(*shield,*data.mOwner,-1,-1,{{1,0,0,0},{}});
    shield->mAttachOffset={{1,0,0,0},parentOffset};

    Key(L,2,"PanelArray");
    if (lua_istable(L,-1)) {
        int panels=lua_gettop(L);
        RResId a(Name(L,panels,"Panel_1").c_str());
        RResId b(Name(L,panels,"Panel_2").c_str());
        shield->CreatePanels(a,b);
    }
    lua_pop(L,1);
    auto* live=sim.mSpawn->Adopt(std::move(shield));
    live->Table().PushArgument(L);
    return 1;
}

template<float Shield::*member> int Set(State L) {
    auto& shield=Field(L);
    shield.*member=LuaArgument(L,2).ToNumber();
    return 0;
}
template<float Shield::*member> int Get(State L) {
    lua_pushnumber(L,gpg::LoadX87(Field(L).*member));
    return 1;
}
int Impact(State L) {
    auto& shield=Field(L);
    shield.OnPanelImpact(SCR_ReadVector3(LuaObject(L,2)));
    return 0;
}
int PanelsOff(State L) { Field(L).DeactivatePanels();return 0; }
int Enable(State L) { Field(L).Activate();return 0; }
int Disable(State L) {
    auto& shield=Field(L);
    shield.Deactivate();
    // No second argument preserves an existing timer, explicit nil clears it.
    if (lua_gettop(L)>1) {
        LuaArgument seconds(L,2);
        shield.mReactivateTick=seconds.IsNil()?0u:unsigned(shield.mSim->mTick)+
            unsigned(FloorToInt(seconds.ToNumber()*10.f));
        shield.mRestoreOldHealth=LuaArgument(L,3).ToBoolean();
    }
    return 0;
}

const LuaBinding create{"_c_CreateShield","_c_CreateShield(spec)",Invoke<Create>};
const LuaBinding methods[]{
    {"SetReflectionPercent","shield:SetReflectionPercent(float)",Invoke<Set<&Shield::mReflectChance>>},
    {"GetReflectionPercent","shield:GetReflectionPercent(float)",Invoke<Get<&Shield::mReflectChance>>},
    {"SetAbsorbPercent","shield:SetAbsorbPercent(float)",Invoke<Set<&Shield::mDamageAbsorb>>},
    {"GetAbsorbPercent","shield:GetAbsorbPercent(float)",Invoke<Get<&Shield::mDamageAbsorb>>},
    {"OnPanelImpact","shield:OnPanelImpact(vector)",Invoke<Impact>},
    {"DeactivatePanels","shield:DeactivatePanels()",Invoke<PanelsOff>},
    {"Activate","shield:Activate()",Invoke<Enable>},
    {"Deactivate","shield:Deactivate([autoReactivateTick, restoreOldHealthOnActivate])",Invoke<Disable>}
};
} // namespace

ShieldLuaBindings::ShieldLuaBindings(LuaInitGroups& groups,Sim* sim)
    : mClass(groups.sim,"moho.shield_methods",ShieldMethods(),"Shield"),
      mBase(groups.sim,ShieldMethods(),EntityMethods(),"Shield","derived from Entity") {
    Shield::RegisterReflection();
    COLLISION_RegisterReflection();
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,create,"<global>",nullptr,sim));
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Shield",&ShieldMethods(),sim));
}
} // namespace Moho

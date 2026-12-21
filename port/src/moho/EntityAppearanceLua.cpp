#include "EntityAppearanceLua.h"
#include "AniLuaInternal.h"
#include "EntityLua.h"
#include "EntityMesh.h"
#include "EntitySpatial.h"
#include "ResourceId.h"
#include "SimulationEnums.h"
#include "LuaDiagnostic.h"
#include "ScmResource.h"
#include "Unit.h"
#include "UnitMesh.h"
#include <cstring>

namespace Moho {
namespace {
using ani_lua::Invoke;

int GetBoneCount(lua_State* L) {                                              // 0x7747f0
    lua_pushnumber(L,float(Entity::Require(L,1)->BoneCount()));
    return 1;
}

int GetBoneName(lua_State* L) {                                               // 0x774940
    auto* entity=Entity::Require(L,1);
    auto* name=entity->BoneName(LuaArgument(L,2).ToInteger());
    if (name) lua_pushstring(L,name);
    else lua_pushnil(L);
    return 1;
}

int RequestRefreshUI(lua_State* L) {                                          // 0x774b00
    Entity::Require(L,1)->mVariable.mUnknown116=true;
    return 0;
}

template<int Fixed> int MeshVisibility(lua_State* L) {
    auto* entity=Entity::Require(L,1);
    bool visible=Fixed<0 ? LuaArgument(L,2).ToBoolean():bool(Fixed);
    SetEntityDisplayFlag(*entity,visible);
    return 0;
}

int SetCollisionTestType(lua_State* L) {                                      // 0x77a140
    auto* entity=Entity::Require(L,1);
    ECollisionTestType type{};
    auto* name=LuaArgument(L,2).ToString();
    LuaSetEnum(L,gpg::REF_MakeDynamic(&type),name ? name:"");
    entity->mUnknown1D8=type;
    return 0;
}

int SetCollisionShape(lua_State* L) {                                         // 0x779dd0
    auto* entity=Entity::Require(L,1);
    auto* name=LuaArgument(L,2).ToString();
    ECollisionShape shape{};
    auto ref=gpg::REF_MakeDynamic(&shape);
    if (!name || !ref.mType->SetLexical(ref,name)) return 0;
    auto value=[L](int index) { return LuaArgument(L,index).ToNumber(); };
    if (shape==COLSHAPE_None) {
        SetEntityCollision(*entity,nullptr);
        return 0;
    }
    gpg::Vector3 center{value(3),value(4),value(5)};
    if (shape==COLSHAPE_Box) {
        gpg::Vector3 extent{value(6),value(7),value(8)};
        draw::Box3f box{center,{{1,0,0},{0,1,0},{0,0,1}},extent};
        SetEntityCollision(*entity,std::make_unique<DColPrimBox>(box,center));
    } else if (shape==COLSHAPE_Sphere) {
        gpg::Sphere sphere{center,value(6)};
        SetEntityCollision(*entity,std::make_unique<DColPrimSphere>(sphere,center));
    }
    return 0;
}

int SetMesh(lua_State* L) {                                                   // 0x77c250
    auto* e=Entity::Require(L,1);
    auto* name=LuaArgument(L,2).ToString();
    if (!name || std::strstr(name,"<none>")) return 0;
    RResId id(name);
    bool reset=!LuaArgument(L,3).ToBoolean();
    if (auto* unit=e->AsUnit()) SetUnitMesh(*unit,id,nullptr,reset,1);
    else SetEntityMesh(*e,id,nullptr,reset,1);
    return 0;
}

int TryCopyPose(lua_State* L) {                                               // 0x897c00
    auto* source=Unit::Require(L,1);
    auto* destination=Entity::Require(L,2);
    auto& mesh=source->mVariable.mScmResource;
    // Distinct SCM resources cannot share a pose, even if they use the
    // same skeleton. In a headless simulation both meshes may be absent.
    if (!mesh || mesh!=destination->mVariable.mScmResource ||
        !source->mActor || !source->mActor->mPose) {
        lua_pushboolean(L,false);
        return 1;
    }
    auto pose=source->mActor->mPose;
    if (!LuaArgument(L,3).ToBoolean()) {
        pose=std::make_shared<CAniPose>(*pose);
        pose->SetTransform(destination->mVariable.mTransform28);
    }
    if (!destination->mSpatial)
        destination->mSpatial=std::make_unique<EntitySpatialState>();
    destination->mSpatial->pose=pose;
    destination->mVariable.mUnknown11A=true;
    destination->mSim->QueueEntityPose(destination->mConstant.mEntity,pose);
    lua_pushboolean(L,true);
    return 1;
}

const LuaBinding methods[]={
    {"GetBoneCount","Entity:GetBoneCount() -- returns number of bones in this entity's skeleton",Invoke<GetBoneCount>},
    {"GetBoneName","Entity:GetBoneName(i) -- return the name of the i'th bone of this entity (counting from 0)",Invoke<GetBoneName>},
    {"RequestRefreshUI","Entity:RequestRefreshUI()",Invoke<RequestRefreshUI>},
    {"SetMeshVisible","Entity:SetMeshVisible(true|false)",Invoke<MeshVisibility<-1>>}, // 0x778340
    {"ShowMesh","ShowMesh()",Invoke<MeshVisibility<1>>},                              // 0x778490
    {"HideMesh","HideMesh()",Invoke<MeshVisibility<0>>},                              // 0x7785c0
    {"SetCollisionShape",
     "Entity:SetCollisionShape(['Box'|'Sphere'|'None'], centerX, centerY, centerZ, [Radius|SizeX,SizeY,SizeZ]) -- size is radius for sphere, x,y,z extent for box",
     Invoke<SetCollisionShape>},
    {"SetCollisionTestType","Entity:SetCollisionTestType(string)",Invoke<SetCollisionTestType>},
    {"SetMesh","Entity:SetMesh(meshBp, bool keepActor): Change mesh on the fly",Invoke<SetMesh>},
};
const LuaBinding copyPose{"TryCopyPose","TryCopyPose(unitFrom,entityTo,bCopyWorldTransform)",
                          Invoke<TryCopyPose>};
} // namespace

EntityAppearanceBindings::EntityAppearanceBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    COLLISION_RegisterReflection();
    SIM_RegisterEnums();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods()));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,copyPose));
}
} // namespace Moho

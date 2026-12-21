#include "PropLua.h"
#include "AniLuaInternal.h"
#include "AniSkel.h"
#include "EntityBoneLua.h"
#include "EntityClass.h"
#include "EntityLua.h"
#include "EntityRuntime.h"
#include "GameRules.h"
#include "LuaVectorMath.h"
#include "MatrixOps.h"
#include "Orientation.h"
#include "Prop.h"
#include "PropCreate.h"
#include "RotationMath.h"
#include "ScmResource.h"
#include "Sim.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
int CreatePropAtBone(lua_State* L) {                                         // 0x809db0
    auto& source=*Entity::Require(L,1);
    LuaStack a(L);
    int bone=LuaBoneIndex(source,a[2]);
    if (a[2].IsNumber() && bone>=0) source.BoneCount();
    auto* name=a[3].ToString();
    auto pose=source.WorldPose(bone);
    auto* prop=CreateProp(*source.mSim,name,pose,1.f,true);
    // The original assumes the prop blueprint was loaded at 0x809f2c.
    if (prop) prop->SetPose(draw::Compose(pose,prop->LocalPose(0).Inverse()));
    if (!prop || !prop->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

void Split(Prop& source,RPropBlueprint& bp,gpg::fastvector<Prop*>& out) {     // 0x808b30
    auto mesh=source.mVariable.mScmResource;
    if (!mesh || !mesh->Skeleton()) return;
    for (auto& bone:mesh->Skeleton()->Bones()) {
        auto local=bone.inverse.Inverse();
        auto scale=source.mVariable.mUnknown0C;
        local.position.x*=scale.x;
        local.position.y*=scale.y;
        local.position.z*=scale.z;
        // The child mesh has a quarter turn about X relative to its parent bone.
        local.rotation=draw::Multiply(local.rotation,{.70710677f,.70710677f,0,0});
        auto pose=draw::Compose(source.mVariable.mTransform28,local);
        auto* child=CreateProp(*source.mSim,&bp,pose,1.f,true);
        if (auto part=child->mVariable.mScmResource) {
            auto extent=part->Bounds().high-part->Bounds().low;
            auto size=bone.bounds.high-bone.bounds.low;
            gpg::Vector3 fit{size.x*scale.x/extent.x,scale.y*size.z/extent.y,scale.z*size.y/extent.z};
            if (auto skel=part->Skeleton();skel && !skel->Bones().empty()) {
                auto root=skel->Bones().front().inverse.position;
                gpg::Vector3 offset{root.x*fit.x,root.z*fit.y,-root.y*fit.z};
                child->SetPose({pose.rotation,pose.rotation.Rotate(offset)+pose.position});
            }
            child->mVariable.mUnknown0C=fit;
            child->mDirty.MoveToTailOf(&child->mSim->mDirty);
        }
        out.InsertRange(out.end(),&child,&child+1);                           // 0x8091e0
    }
    MarkDestroyed(source);
}

int SplitProp(lua_State* L) {                                                // 0x80a150
    auto* source=ani_lua::Require<Prop>(L);
    auto* bp=source->mSim->mRules->FindProp(RResId(LuaArgument(L,2).ToString()));
    gpg::fastvector_n<Prop*,20> parts;
    if (bp) Split(*source,*bp,parts);
    lua_settop(L,0);
    if (!lua_checkstack(L,int(parts.size()))) throw LuaRuntimeError("Too many child props");
    for (auto* part:parts)
        if (!part->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    return int(parts.size());
}

int PushOver(lua_State* L) {                                                 // 0x80a3b0
    auto& entity=*Entity::Require(L,1);
    LuaStack a(L);
    gpg::Vector3 normal{a[2].ToNumber(),a[3].ToNumber(),a[4].ToNumber()};
    float depth=a[5].ToNumber();
    auto pose=entity.mVariable.mTransform28;
    auto point=normal*depth+entity.WorldPose(-1).position;
    if (point.y<pose.position.y) point.y=pose.position.y;
    auto direction=point-pose.position;
    if (draw::Normalize(direction)!=0) {
        auto align=draw::AlignDirections(draw::RotateY(pose.rotation),direction);
        pose.rotation=draw::Multiply(align,pose.rotation);
        draw::Normalize(pose.rotation);
        entity.SetPending(pose,1.f);
    }
    return 0;
}

int AddBoundedProp(lua_State* L) {                                           // 0x80a850
    auto* prop=ani_lua::Require<Prop>(L);                                     // 0x80abb0
    prop->AddBoundedProp(LuaArgument(L,2).ToNumber());
    return 0;
}

int GetMassValue(lua_State* L) {                                             // 0x80aa00
    auto* prop=ani_lua::Require<Prop>(L);
    lua_pushnumber(L,gpg::LoadX87(prop->mReclaimMass));
    return 1;
}

const LuaBinding atBone{"CreatePropAtBone","Entity:CreatePropAtBone(boneindex,prop_blueprint_id)",
    ani_lua::Invoke<CreatePropAtBone>};
const LuaBinding split{"SplitProp",
    "SplitProp(original, blueprint_name) -- split a prop into multiple child props, one per bone; returns all the created props",
    ani_lua::Invoke<SplitProp>};
const LuaBinding pushOver{"PushOver","Entity:PushOver(nx, ny, nz, depth)",ani_lua::Invoke<PushOver>};
const LuaBinding methods[]={
    {"AddBoundedProp","Prop:AddBoundedProp(priority)",ani_lua::Invoke<AddBoundedProp>},
    {"GetMassValue","Prop:GetMassValue",ani_lua::Invoke<GetMassValue>},
};
} // namespace

PropLuaBindings::PropLuaBindings(LuaInitGroups& groups) {
    Prop::RegisterReflection();
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,atBone,"Entity",&EntityMethods()));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,split,"<global>",nullptr));
    mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,pushOver,"Entity",&EntityMethods()));
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Prop",&PropMethods()));
}
} // namespace Moho

#include "EntityAttachLua.h"
#include "AniLuaInternal.h"
#include "EntityBoneLua.h"
#include "EntityLua.h"
#include "LuaVectors.h"
#include "Unit.h"
#include "UnitAttachment.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int Bone(lua_State* L,Entity& entity,int index) {
    LuaArgument arg(L,index);
    int bone=LuaBoneIndex(entity,arg);
    // Both attachment forms query the count but keep even out-of-range values.
    if (arg.IsNumber() && bone>=-2) entity.BoneCount();
    return bone;
}

template<bool withBone> int Attach(lua_State* L) {                            // 0x774f30, 0x775210
    auto& child=*Entity::Require(L,1);
    int childBone=withBone ? Bone(L,child,2):0;
    auto& parent=*Entity::Require(L,withBone ? 3:2);
    int parentBone=Bone(L,parent,withBone ? 4:3);
    VTransform offset{{1,0,0,0},{}};
    if (auto* unit=child.AsUnit()) AttachUnit(*unit,parent,parentBone,childBone,offset);
    else AttachEntity(child,parent,parentBone,childBone,offset);
    return 0;
}

int SetParentOffset(lua_State* L) {                                           // 0x775590
    auto& child=*Entity::Require(L,1);
    child.mAttachOffset={{1,0,0,0},SCR_ReadVector3(LuaObject(L,2))};
    return 0;
}

bool Detach(Entity& child,Entity& parent,bool grounded,bool preserve) {
    if (auto* unit=child.AsUnit()) return DetachUnit(*unit,parent,grounded,preserve);
    return DetachEntity(child,parent);
}

int DetachFrom(lua_State* L) {                                                // 0x775790
    // The original truncates the stack to two slots at 0x7757ce. Its second
    // optional flag always falls back to the first at 0x7758af.
    lua_settop(L,2);
    auto& child=*Entity::Require(L,1);
    bool grounded=LuaArgument(L,2).ToBoolean();
    auto* parent=child.mParent.Get();
    lua_pushboolean(L,parent && Detach(child,*parent,grounded,grounded));
    return 1;
}

int DetachAll(lua_State* L) {                                                 // 0x7759a0
    auto& parent=*Entity::Require(L,1);
    int bone=Bone(L,parent,2);
    bool grounded=LuaArgument(L,3).ToBoolean();
    auto children=EntityChildren(parent);
    for (auto& ref:children)
        if (auto* child=ref.Get(); child && child->mParentBone==bone)
            Detach(*child,parent,grounded,false);
    lua_settop(L,1);
    return 1;
}

int GetParent(lua_State* L) {                                                 // 0x775cb0
    auto* child=Entity::Require(L,1);
    auto* parent=child->mParent.Get();
    if (!(parent ? parent:child)->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}

const LuaBinding methods[]{
    {"AttachTo","Entity:AttachTo(entity, bone)",Invoke<Attach<false>>},
    {"AttachBoneTo","Entity:AttachBoneTo(selfbone, entity, bone)",Invoke<Attach<true>>},
    {"SetParentOffset","Entity:SetParentOffset(vector)",Invoke<SetParentOffset>},
    {"DetachFrom","Entity:DetachFrom([skipBallistic,skipSnap])",Invoke<DetachFrom>},
    {"DetachAll","Entity:DetachAll(bone,[skipBallistic])",Invoke<DetachAll>},
    {"GetParent","Entity:GetParent()",Invoke<GetParent>}
};
} // namespace

EntityAttachLuaBindings::EntityAttachLuaBindings(LuaInitGroups& groups) {
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods()));
}
} // namespace Moho
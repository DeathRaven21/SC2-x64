#include "EntityMeshLua.h"
#include "AniLuaInternal.h"
#include "Entity.h"
#include "EntityLua.h"
#include "MeshBlueprint.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int GetMeshBlueprint(lua_State* L) {                                         // 0x77c480
    auto* mesh=Entity::Require(L,1)->mVariable.mMesh;
    if (!mesh || !mesh->GetLuaObject(L).PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int SetDrawScale(lua_State* L) {                                             // 0x77c610
    auto* entity=Entity::Require(L,1);
    float scale=LuaArgument(L,2).ToNumber();
    entity->mVariable.mUnknown0C={scale,scale,scale};
    entity->mDirty.MoveToTailOf(&entity->mSim->mDirty);
    return 0;
}

const LuaBinding methods[]={
    {"GetMeshBlueprint","Entity:GetMeshBlueprint() -> meshBP",Invoke<GetMeshBlueprint>},
    {"SetDrawScale","Entity:SetDrawScale(size): Change mesh scale on the fly",Invoke<SetDrawScale>},
};
} // namespace

EntityMeshBindings::EntityMeshBindings(LuaInitGroups& groups) {
    Entity::RegisterReflection();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Entity",&EntityMethods()));
}
} // namespace Moho
